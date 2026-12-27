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
 * @file KillingStreak.cpp
 * @brief Killing Streak: the count of critical Kill Commands, and the buff two in a row give.
 */

#include "spells/classes/hunter/beast_mastery/KillingStreak.h"
#include "spells/classes/hunter/pets/OwnerPowerShare.h"
#include "data/dbc/DBCStructure.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "spells/SpellScriptQueries.h"
#include "spells/hooks/AfterCastHook.h"
#include "spells/hooks/AfterHitHook.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/Register.h"

namespace
{
    uint32 const KILL_COMMAND_HIT = 83381;              ///< the pet's blow of a Kill Command
    uint32 const STREAK_TALENT[] = { 82749, 82748 };    ///< highest first
    uint32 const STREAK_BUFF[] = { 94006, 94007 };      ///< rank 1, rank 2

    /// The count and the last blow's critical are two words of the talent's own aura.
    SpellEffectIndex const COUNT_WORD = EFFECT_INDEX_0;
    SpellEffectIndex const CRIT_WORD = EFFECT_INDEX_1;

    /// The Killing Streak rank `hunter` holds; 0 without the talent.
    uint32 HeldStreak(Unit& hunter)
    {
        for (uint32 rank : STREAK_TALENT)
        {
            if (ScriptWordOf(hunter, rank, COUNT_WORD))
            {
                return rank;
            }
        }
        return 0;
    }

    /// Runs for every blow that lands, an absorbed one too.
    SpellHandlerOutcome<void> Landed(AfterHitContext& ctx)
    {
        if (Unit* hunter = Hunter::HunterOfPet(ctx.caster))
        {
            if (uint32 const rank = HeldStreak(*hunter))
            {
                *ScriptWordOf(*hunter, rank, CRIT_WORD) = ctx.crit ? 1 : 0;
            }
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// Runs after the blow whatever its result: the buff is used up by it, then the blow is counted, so that an
    /// empowered critical is the first of the next pair.
    SpellHandlerOutcome<void> Struck(AfterCastContext& ctx)
    {
        Unit* hunter = Hunter::HunterOfPet(ctx.caster);
        if (!hunter)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        for (uint32 buff : STREAK_BUFF)
        {
            hunter->Auras().RemoveAurasDueToSpell(buff);
        }
        if (uint32 const rank = HeldStreak(*hunter))
        {
            int32* count = ScriptWordOf(*hunter, rank, COUNT_WORD);
            int32* critical = ScriptWordOf(*hunter, rank, CRIT_WORD);
            Hunter::Streak const next = Hunter::NextStreak(uint32(*count), *critical != 0);
            *count = int32(next.crits);
            *critical = 0;
            if (next.lit)
            {
                hunter->CastSpell(hunter, rank == STREAK_TALENT[0] ? STREAK_BUFF[1] : STREAK_BUFF[0], true);
            }
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// No event takes the buff's charge: the event at the end of the hunter's cast comes before the pet strikes.
    SpellHandlerOutcome<bool> KeepCharge(CheckProcContext& /*ctx*/)
    {
        return SpellHandlerOutcome<bool>::Return(false);
    }
}

Hunter::Streak Hunter::NextStreak(uint32 crits, bool critical)
{
    Streak next = { critical ? crits + 1 : 0, false };
    if (next.crits >= 2)
    {
        next.crits = 0;
        next.lit = true;
    }
    return next;
}

uint32 Hunter::RegisterKillingStreak(SpellHandlerRegistry& registry)
{
    uint32 rows = 0;
    rows += RegisterScript<AfterHitHook>(registry, KILL_COMMAND_HIT, &Landed) ? 1 : 0;
    rows += RegisterScript<AfterCastHook>(registry, KILL_COMMAND_HIT, &Struck) ? 1 : 0;
    rows += RegisterRanks<CheckProcHook>(registry, STREAK_BUFF, &KeepCharge);
    return rows;
}
