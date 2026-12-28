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


#include "spells/classes/druid/balance/Innervate.h"
#include "data/dbc/DBCStructure.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "spells/data/SpellMgr.h"
#include "spells/hooks/AuraAmountHook.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/Register.h"

namespace
{
    uint32 const INNERVATE = 29166;
    uint32 const GLYPH_OF_INNERVATE = 54832;
    uint32 const GLYPH_MANA = 54833;                ///< what the glyph gives the druid
    uint32 const DREAMSTATE_RANKS[] = { 33597, 33599 };     ///< effect 0: the percent more on himself

    int32 DreamstatePercent(Unit const& druid)
    {
        for (uint32 rank : DREAMSTATE_RANKS)
        {
            if (SpellAuraHolder* held = druid.Auras().GetSpellAuraHolder(rank))
            {
                return AuraHandle(*held).Amount(EFFECT_INDEX_0);
            }
        }
        return 0;
    }

    /// The client's amount is the percent of the whole duration; the tick's amount is mana.
    SpellHandlerOutcome<void> InnervateAmount(AuraAmountContext& ctx)
    {
        SpellEffectEntry const* effect = ctx.spell.GetSpellEffect(ctx.effIndex);
        if (ctx.effIndex == EFFECT_INDEX_0 && effect && effect->EffectAuraPeriod)
        {
            uint32 const ticks = uint32(GetSpellDuration(&ctx.spell)) / effect->EffectAuraPeriod;
            bool const onSelf = ctx.caster == &ctx.target;
            int32 const percent = ctx.amount + (onSelf ? DreamstatePercent(ctx.target) : 0);
            ctx.amount = Druid::InnervateTick(ctx.target.GetMaxPower(POWER_MANA), percent, onSelf, ticks);
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// The glyph pays the druid once, when he innervates another; a saved Innervate coming back at login and a stolen
    /// one pay nothing.
    SpellHandlerOutcome<void> InnervateApplied(AuraApplyContext& ctx)
    {
        if (ctx.real && !ctx.target.IsLoading() && !ctx.aura.Stolen() && ctx.caster && ctx.caster != &ctx.target &&
            ctx.caster->Auras().HasAura(GLYPH_OF_INNERVATE))
        {
            ctx.CastTriggeredFrom(*ctx.caster, *ctx.caster, GLYPH_MANA);
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

int32 Druid::InnervateTick(uint32 maxMana, int32 percent, bool onSelf, uint32 ticks)
{
    if (percent <= 0 || !ticks)
    {
        return 0;
    }
    return int32(uint64(maxMana) * percent / (uint64(100) * (onSelf ? 1 : 4) * ticks));
}

uint32 Druid::RegisterInnervate(SpellHandlerRegistry& registry)
{
    uint32 rows = RegisterScript<AuraAmountHook>(registry, INNERVATE, &InnervateAmount) ? 1 : 0;
    rows += RegisterScript<AuraApplyHook>(registry, INNERVATE, &InnervateApplied) ? 1 : 0;
    return rows;
}
