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

/**
 * @file ImprovedSteadyShot.cpp
 * @brief Improved Steady Shot. The count stands in the script word of the talent's aura, so it dies with the talent.
 */

#include "spells/classes/hunter/marksmanship/ImprovedSteadyShot.h"
#include "spells/classes/hunter/Hunter.h"
#include "data/dbc/DBCStructure.h"
#include "data/dbc/SharedDefines.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "spells/data/SpellMgr.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/LaunchHook.h"
#include "spells/hooks/Register.h"

namespace
{
    uint32 const STEADY_SHOT = 56641;
    uint32 const SILENCING_SHOT = 34490;            ///< a shot without a global cooldown
    uint32 const STEADY_HASTE = 53220;
    uint32 const IMPROVED_STEADY_SHOT[] = { 53221, 53222, 53224 };

    /// Another shot of his, as it goes off, starts the count anew. The talent itself never procs anything.
    SpellHandlerOutcome<bool> BreakPair(CheckProcContext& ctx)
    {
        if ((ctx.procEx & PROC_EX_CAST_END) && ctx.procSpell && Hunter::BreaksSteadyPair(*ctx.procSpell))
        {
            ctx.aura.ScriptWord(EFFECT_INDEX_0) = 0;
        }
        return SpellHandlerOutcome<bool>::Return(false);
    }

    /// The buff has one charge that no shot drops: it lasts its own time.
    SpellHandlerOutcome<bool> KeepHaste(CheckProcContext& /*ctx*/)
    {
        return SpellHandlerOutcome<bool>::Return(false);
    }
}

Hunter::SteadyPair Hunter::SteadyPairAfter(int32 count, bool steady)
{
    if (!steady)
    {
        return { 0, false };
    }
    return count >= 1 ? SteadyPair{ 0, true } : SteadyPair{ 1, false };
}

bool Hunter::BreaksSteadyPair(SpellEntry const& spell)
{
    return spell.GetSpellFamilyName() == SPELLFAMILY_HUNTER && spell.GetDmgClass() == SPELL_DAMAGE_CLASS_RANGED &&
           spell.ID != STEADY_SHOT && !spell.HasAttribute(SPELL_ATTR_EX2_AUTOREPEAT_FLAG) &&
           (spell.GetStartRecoveryTime() > 0 || spell.ID == SILENCING_SHOT);
}

void Hunter::CountSteadyShot(LaunchContext& ctx)
{
    uint32 const rank = HeldRank(ctx.caster, { IMPROVED_STEADY_SHOT[2], IMPROVED_STEADY_SHOT[1],
                                               IMPROVED_STEADY_SHOT[0] });
    SpellAuraHolder* holder = rank ? ctx.caster.Auras().GetSpellAuraHolder(rank) : NULL;
    if (!holder)
    {
        return;
    }
    AuraHandle talent(*holder);
    SteadyPair const pair = SteadyPairAfter(talent.ScriptWord(EFFECT_INDEX_0), true);
    talent.ScriptWord(EFFECT_INDEX_0) = pair.count;
    if (pair.complete)
    {
        int32 basePoints[MAX_EFFECT_INDEX] = { talent.Amount(EFFECT_INDEX_0), 0, 0 };
        ctx.CastTriggered(ctx.caster, STEADY_HASTE, basePoints);
    }
}

uint32 Hunter::RegisterImprovedSteadyShot(SpellHandlerRegistry& registry)
{
    uint32 rows = RegisterRanks<CheckProcHook>(registry, IMPROVED_STEADY_SHOT, &BreakPair);
    rows += RegisterScript<CheckProcHook>(registry, STEADY_HASTE, &KeepHaste) ? 1 : 0;
    return rows;
}
