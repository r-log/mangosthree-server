/**
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * MaNGOS is a full featured server for World of Warcraft, supporting
 * the following clients: 1.12.x, 2.4.3, 3.3.5a, 4.3.4a and 5.4.8
 *
 * Copyright (C) 2005-2026 MaNGOS <https://www.getmangos.eu>
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program. If not, see <https://www.gnu.org/licenses/>.
 *
 * World of Warcraft, and all World of Warcraft or Warcraft art, images,
 * and lore are copyrighted by Blizzard Entertainment, Inc.
 */

#include "spells/classes/shaman/restoration/EarthShield.h"
#include "spells/data/SpellMgr.h"
#include "entities/unit/Unit.h"
#include "data/dbc/DBCStores.h"
#include "spells/hooks/AuraAmountHook.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/hooks/Register.h"
#include "entities/unit/UnitAuras.h"
#include "entities/unit/UnitCombat.h"

#include <cstdint>

namespace
{
    typedef SpellHandlerOutcome<SpellAuraProcResult> ProcOutcome;

    /// Earth Shield (974): effect 0 is the dummy that holds the amount and the proc, effect 1 reduces pushback.
    uint32 const EARTH_SHIELD = 974;
    /// The heal a charge casts at the holder.
    uint32 const EARTH_SHIELD_HEAL = 379;
    /// Glyph of Earth Shield: its effect 0 holds the percent the heal grows by.
    uint32 const GLYPH_OF_EARTH_SHIELD = 63279;

    /// The percent Glyph of Earth Shield's effect 0 holds for `caster`; 0 without the glyph.
    int32 GlyphPercent(Unit const& caster)
    {
        SpellAuraHolder* holder = caster.Auras().GetSpellAuraHolder(GLYPH_OF_EARTH_SHIELD);
        return holder ? AuraHandle(*holder).Amount(EFFECT_INDEX_0) : 0;
    }

    /// 974 effect 0, at the aura's construction: the amount a charge heals for, fixed now (Shaman::EarthShieldShare,
    /// the done call for 974, the glyph). Neither Deep Healing nor the holder's healing taken is in it: the retail
    /// 4.3.4 sniff (build 15595) shows the same amount, 5155, on two holders at 0.627 and 0.766 of their health, and
    /// the holder's bonus (1.0601) only in the heals, 5465 = 5155 x 1.0601, which take it themselves (the heal 379's
    /// own taken call). A player caster only; a unit with no caster, a creature's cast and an aura loaded from the
    /// character's saved list keep the amount they hold (a saved amount already carries the bonuses).
    SpellHandlerOutcome<void> EarthShieldAmount(AuraAmountContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_0 || !ctx.caster || ctx.caster->GetTypeId() != TYPEID_PLAYER ||
            ctx.target.IsLoading())
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        Unit& caster = *ctx.caster;
        int32 const share = Shaman::EarthShieldShare(caster.Combat().SpellBaseHealingBonusDone(SPELL_SCHOOL_MASK_NATURE),
                                                     Shaman::EarthShieldCoefficient());
        int32 amount = int32(caster.Combat().SpellHealingBonusDone(&ctx.target, &ctx.spell, ctx.amount + share,
                                                          SPELL_DIRECT_DAMAGE));
        ctx.amount = Shaman::EarthShieldGlyphed(amount, GlyphPercent(caster));
        return SpellHandlerOutcome<void>::Continue();
    }

    /// 974 effect 0, on a proc: the holder casts the heal 379 at himself with the shield's amount, as the aura's
    /// caster's heal (the trigger is this aura). The proc cooldown of the shield's proc row (3 seconds) is kept on 379
    /// for a player holder; a heal refused by it fails the proc, so no charge falls. The engine drops the charge. The
    /// heal of a hit is cast once the hit is off the health (the sniff's heals follow the lowered health).
    ProcOutcome EarthShieldProc(OnProcContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_0)
        {
            return ProcOutcome::Continue();
        }
        int32 const points[MAX_EFFECT_INDEX] = { ctx.triggerAmount, 0, 0 };
        return ProcOutcome::Return(ctx.CastTriggeredAfterHit(EARTH_SHIELD_HEAL, points) ? SPELL_AURA_PROC_OK
                                                                                      : SPELL_AURA_PROC_FAILED);
    }
}

uint32 Shaman::RegisterEarthShield(SpellHandlerRegistry& registry)
{
    uint32 rows = RegisterScript<AuraAmountHook>(registry, EARTH_SHIELD, &EarthShieldAmount) ? 1 : 0;
    rows += RegisterScript<OnProcHook>(registry, EARTH_SHIELD, &EarthShieldProc) ? 1 : 0;
    return rows;
}

float Shaman::EarthShieldCoefficient()
{
    return 0.1949f;
}

int32 Shaman::EarthShieldShare(int32 healingPower, float coefficient)
{
    return healingPower > 0 ? int32(healingPower * coefficient) : 0;
}

int32 Shaman::EarthShieldGlyphed(int32 amount, int32 glyphPercent)
{
    if (amount <= 0)
    {
        return 0;
    }
    int64_t const raised = int64_t(amount) * (100 + glyphPercent) / 100;
    return raised > INT32_MAX ? INT32_MAX : int32(raised);
}
