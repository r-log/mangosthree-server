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

#include "spells/classes/paladin/protection/JudgementsOfTheJust.h"
#include "entities/unit/Unit.h"
#include "spells/data/SpellMgr.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/hooks/Register.h"

namespace
{
    typedef SpellHandlerOutcome<SpellAuraProcResult> ProcOutcome;

    /// Judgements of the Just's two ranks, Judgement and the slow the talent casts.
    uint32 const JUDGEMENTS_OF_THE_JUST_RANKS[] = { 53695, 53696 };
    uint32 const JUDGEMENT = 20271;
    uint32 const SLOW = 68055;

    /// The effect of each rank that procs: the first, the flat modifier of the slow. The second effect only lengthens
    /// the seals' judgements.
    SpellEffectIndex const PROC_EFFECT = EFFECT_INDEX_0;

    /// The two ranks, the check: the Judgement's own landed hit and nothing else.
    SpellHandlerOutcome<bool> JustCheckProc(CheckProcContext& ctx)
    {
        return SpellHandlerOutcome<bool>::Return(
            Paladin::JudgementsOfTheJustProcs(ctx.procSpell ? ctx.procSpell->ID : 0, ctx.procEx));
    }

    /// The two ranks, the proc: the first effect casts the slow at the Judgement's target, triggered by the aura and
    /// with no amount of its own (the talent's modifier on the slow gives it, and a custom amount would count it
    /// twice). The other effect does nothing.
    ProcOutcome JustProc(OnProcContext& ctx)
    {
        if (ctx.effIndex != PROC_EFFECT || !ctx.victim)
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
        }
        ctx.CastTriggered(*ctx.victim, SLOW);
        return ProcOutcome::Return(SPELL_AURA_PROC_OK);
    }
}

bool Paladin::JudgementsOfTheJustProcs(uint32 procSpell, uint32 procEx)
{
    return procSpell == JUDGEMENT && (procEx & (PROC_EX_NORMAL_HIT | PROC_EX_CRITICAL_HIT)) != 0;
}

uint32 Paladin::RegisterJudgementsOfTheJust(SpellHandlerRegistry& registry)
{
    uint32 rows = RegisterRanks<CheckProcHook>(registry, JUDGEMENTS_OF_THE_JUST_RANKS, &JustCheckProc);
    rows += RegisterRanks<OnProcHook>(registry, JUDGEMENTS_OF_THE_JUST_RANKS, &JustProc);
    return rows;
}
