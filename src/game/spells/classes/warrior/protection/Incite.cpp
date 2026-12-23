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

#include "spells/classes/warrior/protection/Incite.h"
#include "spells/data/SpellMgr.h"
#include "spells/SpellScriptQueries.h"
#include "entities/unit/Unit.h"
#include "Time/GameTime.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/hooks/Register.h"

namespace
{
    typedef SpellHandlerOutcome<SpellAuraProcResult> ProcOutcome;

    /// 50685, 50686, 50687: the ranks of Incite.
    uint32 const INCITE_RANKS[] = { Warrior::INCITE_RANK_1, Warrior::INCITE_RANK_2, Warrior::INCITE_RANK_3 };

    /// The effect of each rank that casts the buff (aura 42).
    SpellEffectIndex const PROC_EFFECT = EFFECT_INDEX_1;

    /// The script word of the rank's holder that keeps the stamp of 86627's last spend (Warrior::InciteStamp).
    SpellEffectIndex const STAMP_WORD = EFFECT_INDEX_0;

    /// 86627, its first effect, at the cast end that spends its charge: when that cast is Heroic Strike's, the game
    /// time is stamped into the word of the warrior's Incite holder, and the engine then drops the charge as it does
    /// for any proc. Heroic Strike's cast end and its hit run in one Spell::cast, so the critical of that hit finds
    /// the stamp equal to its own game time (the guaranteed critical); a charge spent by another spell stamps the time
    /// of that cast, which no Heroic Strike critical shares, so it marks nothing.
    ProcOutcome InciteSpend(OnProcContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_0 || !(ctx.procEx & PROC_EX_CAST_END) || !ctx.procSpell ||
            ctx.procSpell->ID != Warrior::HEROIC_STRIKE)
        {
            return ProcOutcome::Continue();
        }
        for (uint32 rank : INCITE_RANKS)
        {
            if (int32* word = ScriptWordOf(ctx.caster, rank, STAMP_WORD))
            {
                *word = Warrior::InciteStamp(GameTime::GetGameTimeMS());
                break;
            }
        }
        return ProcOutcome::Continue();
    }

    /// 50685, 50686, 50687, their second effect: a critical at the game time the stamp holds is the guaranteed one,
    /// which fails the proc; any other critical lets the engine's handler cast 86627. Every critical clears the stamp.
    ProcOutcome InciteProc(OnProcContext& ctx)
    {
        if (ctx.effIndex != PROC_EFFECT || !(ctx.procEx & PROC_EX_CRITICAL_HIT))
        {
            return ProcOutcome::Continue();
        }
        int32& word = ctx.aura.ScriptWord(STAMP_WORD);
        int32 const stamp = word;
        word = 0;
        if (Warrior::InciteIsGuaranteed(stamp, GameTime::GetGameTimeMS()))
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
        }
        return ProcOutcome::Continue();
    }
}

uint32 Warrior::RegisterIncite(SpellHandlerRegistry& registry)
{
    uint32 const rows = RegisterRanks<OnProcHook>(registry, INCITE_RANKS, &InciteProc);
    return RegisterScript<OnProcHook>(registry, Warrior::INCITE_BUFF, &InciteSpend) ? rows + 1 : rows;
}

int32 Warrior::InciteStamp(uint32 nowMs)
{
    return nowMs ? int32(nowMs) : 1;
}

bool Warrior::InciteIsGuaranteed(int32 stamp, uint32 nowMs)
{
    return stamp != 0 && stamp == InciteStamp(nowMs);
}
