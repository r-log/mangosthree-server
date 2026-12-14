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
#include "entities/Unit.h"
#include "DBCStores.h"
#include "GameTime.h"

namespace
{
    typedef SpellHandlerOutcome<SpellAuraProcResult> ProcOutcome;

    /// 50685, 50686, 50687: the ranks of Incite.
    uint32 const INCITE_RANKS[] = { Warrior::INCITE_RANK_1, Warrior::INCITE_RANK_2, Warrior::INCITE_RANK_3 };

    /// The effect of each rank that casts the buff (aura 42).
    SpellEffectIndex const PROC_EFFECT = EFFECT_INDEX_1;

    /// The script word of the rank's holder that keeps the end of the last buff.
    SpellEffectIndex const BUFF_END_WORD = EFFECT_INDEX_0;

    /// The buff's duration in milliseconds from the client data; 0 when the spell is not found.
    int32 BuffDurationMs()
    {
        SpellEntry const* buff = sSpellStore.LookupEntry(Warrior::INCITE_BUFF);
        return buff ? GetSpellDuration(buff) : 0;
    }

    /// 50685, 50686, 50687, their second effect: a critical that is the guaranteed one (the word's time not reached and
    /// no 86627 held, the charge having gone at the cast end) fails the proc and clears the word; any other critical
    /// sets the word to the end of the buff the proc casts and lets the engine's handler cast it.
    ProcOutcome InciteProc(OnProcContext& ctx)
    {
        if (ctx.effIndex != PROC_EFFECT || !(ctx.procEx & PROC_EX_CRITICAL_HIT))
        {
            return ProcOutcome::Continue();
        }
        int32& word = ctx.aura.ScriptWord(BUFF_END_WORD);
        uint32 const now = GameTime::GetGameTimeMS();
        if (Warrior::InciteIsGuaranteed(word, now, ctx.caster.HasAura(Warrior::INCITE_BUFF)))
        {
            word = 0;
            return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
        }
        word = Warrior::InciteWord(now, BuffDurationMs());
        return ProcOutcome::Continue();
    }
}

uint32 Warrior::RegisterIncite(SpellHandlerRegistry& registry)
{
    return RegisterRanks<OnProcHook>(registry, INCITE_RANKS, &InciteProc);
}

int32 Warrior::InciteWord(uint32 nowMs, int32 durationMs)
{
    int32 const word = int32(nowMs + uint32(durationMs > 0 ? durationMs : 0));
    return word ? word : 1;
}

bool Warrior::InciteIsGuaranteed(int32 word, uint32 nowMs, bool holdsBuff)
{
    return word != 0 && !holdsBuff && int32(uint32(word) - nowMs) > 0;
}
