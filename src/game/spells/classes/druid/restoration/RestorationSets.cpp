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


#include "spells/classes/druid/restoration/RestorationSets.h"
#include "data/dbc/DBCStructure.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "spells/classes/druid/restoration/Revitalize.h"
#include "spells/hooks/AfterCastHook.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/hooks/Register.h"

namespace
{
    uint32 const TIER12_TWO_PIECES = 99013;
    uint32 const HEARTFIRE = 99007;                 ///< gives the amount it is handed
    uint32 const TIER13_TWO_PIECES = 105715;
    uint32 const NATURAL_HARMONY = 105713;
    uint32 const INNERVATE = 29166;

    typedef SpellHandlerOutcome<SpellAuraProcResult> ProcOutcome;

    SpellHandlerOutcome<bool> HeartfireFromTicks(CheckProcContext& ctx)
    {
        uint32 const spell = ctx.procSpell ? ctx.procSpell->ID : 0;
        return SpellHandlerOutcome<bool>::Return(Druid::TickOf(spell, ctx.procEx, { 33763, 94447 }));
    }

    /// The aura's value is the percent of base mana.
    ProcOutcome HeartfireProcs(OnProcContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_0)
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_CANT_TRIGGER);
        }
        int32 points[MAX_EFFECT_INDEX] = { Druid::BaseManaShare(ctx.caster.GetCreateMana(), ctx.triggerAmount), 0, 0 };
        if (points[EFFECT_INDEX_0] <= 0 || !ctx.CastTriggered(ctx.caster, HEARTFIRE, points))
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
        }
        return ProcOutcome::Return(SPELL_AURA_PROC_OK);
    }

    /// The bonus never procs from a spell hit: Innervate's cast gives the buff.
    SpellHandlerOutcome<bool> NaturalHarmonyNeverProcs(CheckProcContext& /*ctx*/)
    {
        return SpellHandlerOutcome<bool>::Return(false);
    }

    SpellHandlerOutcome<void> InnervateCast(AfterCastContext& ctx)
    {
        if (ctx.caster.Auras().HasAura(TIER13_TWO_PIECES))
        {
            ctx.CastTriggered(ctx.caster, NATURAL_HARMONY);
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

int32 Druid::BaseManaShare(uint32 baseMana, int32 percent)
{
    return percent > 0 ? int32(uint64(baseMana) * percent / 100) : 0;
}

uint32 Druid::RegisterRestorationSets(SpellHandlerRegistry& registry)
{
    uint32 rows = RegisterScript<CheckProcHook>(registry, TIER12_TWO_PIECES, &HeartfireFromTicks) ? 1 : 0;
    rows += RegisterScript<OnProcHook>(registry, TIER12_TWO_PIECES, &HeartfireProcs) ? 1 : 0;
    rows += RegisterScript<CheckProcHook>(registry, TIER13_TWO_PIECES, &NaturalHarmonyNeverProcs) ? 1 : 0;
    rows += RegisterScript<AfterCastHook>(registry, INNERVATE, &InnervateCast) ? 1 : 0;
    return rows;
}
