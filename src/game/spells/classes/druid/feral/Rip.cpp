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

#include "spells/classes/druid/feral/Rip.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "entities/unit/UnitCombat.h"
#include "data/dbc/DBCStores.h"
#include "spells/SpellScriptQueries.h"
#include "spells/hooks/AfterHitHook.h"
#include "spells/hooks/AuraAmountHook.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/Register.h"

#include <algorithm>

namespace
{
    uint32 const RIP = 1079;
    uint32 const SHRED = 5221;
    uint32 const MANGLE_CAT = 33876;
    uint32 const GLYPH_OF_BLOODLETTING = 54815;
    /// An item's dummy aura that adds its amount to each Rip tick for every combo point.
    uint32 const RIP_PER_POINT_ITEM = 34241;

    /// The share of attack power each combo point adds to a tick: only the spell's text holds it.
    float const RIP_ATTACK_POWER_PER_POINT = 0.0207f;

    /// The tick is made here, before the cast's finish clears the combo points, and the done bonus is taken once at the
    /// apply: attack power and combo points are those of the application.
    SpellHandlerOutcome<void> RipAmount(AuraAmountContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_0 || !ctx.caster || ctx.caster->GetTypeId() != TYPEID_PLAYER)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        uint32 const points = Spells::ComboPointsOf(*ctx.caster);
        if (SpellAuraHolder* item = ctx.caster->Auras().GetSpellAuraHolder(RIP_PER_POINT_ITEM))
        {
            ctx.amount += int32(points) * AuraHandle(*item).Amount(EFFECT_INDEX_0);
        }
        ctx.amount += Druid::RipAttackPowerPart(ctx.caster->GetTotalAttackPowerValue(BASE_ATTACK), points);
        return SpellHandlerOutcome<void>::Continue();
    }

    /// Glyph of Bloodletting: a Shred or Mangle (Cat) that hit lengthens the druid's own Rip on the target; another
    /// druid's Rip is not his. The holder's word keeps what was added, and a new Rip is a new holder.
    SpellHandlerOutcome<void> Bloodletting(AfterHitContext& ctx)
    {
        if (ctx.heal || !ctx.caster.Auras().HasAura(GLYPH_OF_BLOODLETTING))
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        SpellAuraHolder* rip = ctx.target.Auras().GetSpellAuraHolder(RIP, ctx.caster.GetObjectGuid());
        SpellEntry const* glyph = sSpellStore.LookupEntry(GLYPH_OF_BLOODLETTING);
        if (!rip || !glyph)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        UnitCombat& combat = ctx.caster.Combat();
        AuraHandle held(*rip);
        int32& added = held.ScriptWord(EFFECT_INDEX_0);
        int32 const ms = Druid::BloodlettingMs(added,
                                               combat.CalculateSpellDamage(&ctx.target, glyph, EFFECT_INDEX_0),
                                               combat.CalculateSpellDamage(&ctx.target, glyph, EFFECT_INDEX_1));
        if (ms > 0)
        {
            held.Lengthen(ms);
            added += ms;
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

int32 Druid::RipAttackPowerPart(float attackPower, uint32 comboPoints)
{
    return int32(RIP_ATTACK_POWER_PER_POINT * attackPower * float(comboPoints) + 0.5f);
}

int32 Druid::BloodlettingMs(int32 alreadyMs, int32 stepSeconds, int32 mostSeconds)
{
    return std::max(0, std::min(stepSeconds * IN_MILLISECONDS, mostSeconds * IN_MILLISECONDS - alreadyMs));
}

uint32 Druid::RegisterRip(SpellHandlerRegistry& registry)
{
    uint32 rows = RegisterScript<AuraAmountHook>(registry, RIP, &RipAmount) ? 1 : 0;
    rows += RegisterScript<AfterHitHook>(registry, SHRED, &Bloodletting) ? 1 : 0;
    rows += RegisterScript<AfterHitHook>(registry, MANGLE_CAT, &Bloodletting) ? 1 : 0;
    return rows;
}
