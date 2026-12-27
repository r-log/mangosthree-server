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
 * @file SniperTraining.cpp
 * @brief The second-by-second tick of Sniper Training. The count of the seconds stood is the holder's script word;
 * moving sets it back, turning on the spot or being held there does not.
 */

#include "spells/classes/hunter/survival/SniperTraining.h"
#include "data/dbc/DBCStructure.h"
#include "entities/unit/Unit.h"
#include "movement/MovementInfo.h"
#include "spells/hooks/PeriodicTickHook.h"
#include "spells/hooks/Register.h"

namespace
{
    uint32 const SNIPER_TRAINING_RANK_1 = 53302;
    uint32 const SNIPER_TRAINING_RANK_2 = 53303;
    uint32 const SNIPER_TRAINING_RANK_3 = 53304;

    /// The seconds between two gifts of the buff to a hunter who goes on standing (captures of build 15595).
    int32 const RENEW_SECONDS = 5;

    /// The buff of the talent's rank.
    uint32 BuffOf(uint32 talent)
    {
        return talent == SNIPER_TRAINING_RANK_1 ? 64418 : talent == SNIPER_TRAINING_RANK_2 ? 64419 : 64420;
    }

    /// The movement flags of a hunter who leaves his place; the root's flag says that he cannot.
    uint32 const MOVES = uint32(movementFlagsMask) & ~uint32(MOVEFLAG_ROOT);

    /// The talent's effect 0 ticks each second; its amount is the seconds he has to stand.
    SpellHandlerOutcome<void> Stand(PeriodicTickContext& ctx)
    {
        int32& stood = ctx.aura.ScriptWord(EFFECT_INDEX_0);
        if ((ctx.target.WireFlags() & MOVES) != 0)
        {
            stood = 0;
        }
        else if (Hunter::SniperTrainingIsDue(++stood, ctx.aura.Amount(EFFECT_INDEX_0)))
        {
            ctx.CastTriggeredByAura(ctx.target, BuffOf(ctx.spell.ID));
        }
        return SpellHandlerOutcome<void>::Return();
    }
}

bool Hunter::SniperTrainingIsDue(int32 stood, int32 needed)
{
    return stood >= needed && (stood - needed) % RENEW_SECONDS == 0;
}

uint32 Hunter::RegisterSniperTraining(SpellHandlerRegistry& registry)
{
    uint32 rows = 0;
    for (uint32 talent : { SNIPER_TRAINING_RANK_1, SNIPER_TRAINING_RANK_2, SNIPER_TRAINING_RANK_3 })
    {
        rows += RegisterScript<PeriodicTickHook>(registry, talent, &Stand) ? 1 : 0;
    }
    return rows;
}
