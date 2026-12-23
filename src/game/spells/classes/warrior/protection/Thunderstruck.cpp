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


#include "spells/classes/warrior/protection/Thunderstruck.h"
#include "spells/classes/warrior/arms/ArmsShared.h"
#include "entities/unit/Unit.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/hooks/Register.h"

namespace
{
    typedef SpellHandlerOutcome<SpellAuraProcResult> ProcOutcome;

    uint32 const THUNDERSTRUCK_RANKS[] = { Warrior::THUNDERSTRUCK_RANK_1, Warrior::THUNDERSTRUCK_RANK_2 };

    /// The effect that casts the buff, and the script words of the aura's holder: the last proc spell and the server
    /// update it came in (FirstProcOfCast).
    SpellEffectIndex const TRIGGER_EFFECT = EFFECT_INDEX_1;
    SpellEffectIndex const LAST_SPELL_WORD = EFFECT_INDEX_0;
    SpellEffectIndex const LAST_UPDATE_WORD = EFFECT_INDEX_1;

    /// 80979 and 80980, their trigger effect, at a hit of a spell of his (the data's row keeps it to Thunder Clap): the
    /// first hit of a cast goes on, so the engine casts the buff once; the later hits of the same cast, the other
    /// enemies it reached in the same server update, cannot trigger it.
    ProcOutcome ThunderstruckProc(OnProcContext& ctx)
    {
        if (ctx.effIndex != TRIGGER_EFFECT)
        {
            return ProcOutcome::Continue();
        }
        if (!Warrior::FirstProcOfCast(ctx.aura, ctx.procSpell, LAST_SPELL_WORD, LAST_UPDATE_WORD))
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_CANT_TRIGGER);
        }
        return ProcOutcome::Continue();
    }
}

uint32 Warrior::RegisterThunderstruck(SpellHandlerRegistry& registry)
{
    return RegisterRanks<OnProcHook>(registry, THUNDERSTRUCK_RANKS, &ThunderstruckProc);
}
