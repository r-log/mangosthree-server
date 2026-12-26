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

#include "spells/classes/deathknight/frost/ChillOfTheGrave.h"
#include "spells/classes/deathknight/frost/Cinderglacier.h"
#include "data/dbc/DBCStructure.h"
#include "entities/unit/Unit.h"
#include "spells/hooks/AfterCastHook.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/Register.h"

namespace
{
    uint32 const CHILL_OF_THE_GRAVE_GAIN = 50480;
    /// The talent's ranks, the second first.
    uint32 const CHILL_OF_THE_GRAVE_RANKS[] = { 50115, 49149 };
    /// Icy Touch, Chains of Ice, Obliterate, Howling Blast.
    uint32 const CHILL_OF_THE_GRAVE_SPELLS[] = { 45477, 45524, 49020, 49184 };

    /// 49149, 50115: the client's proc stays quiet; the casts below give the runic power.
    SpellHandlerOutcome<bool> ChillOfTheGraveCheckProc(CheckProcContext& /*ctx*/)
    {
        return SpellHandlerOutcome<bool>::Return(false);
    }

    /// The four spells at their cast's end: one gain for a cast that landed on at least one enemy, and the charge of
    /// Cinderglacier a Howling Blast owes (this row holds the after-cast key of the four).
    SpellHandlerOutcome<void> ChillOfTheGraveGain(AfterCastContext& ctx)
    {
        DeathKnight::SpendCinderglacierAfterCast(ctx);
        if (ctx.enemiesHit != 0)
        {
            int32 const points[MAX_EFFECT_INDEX] =
            {
                DeathKnight::HeldRankAmount(ctx.caster, { CHILL_OF_THE_GRAVE_RANKS[0], CHILL_OF_THE_GRAVE_RANKS[1] },
                                            EFFECT_INDEX_0), 0, 0
            };
            if (points[EFFECT_INDEX_0] > 0)
            {
                ctx.CastTriggered(ctx.caster, CHILL_OF_THE_GRAVE_GAIN, points);
            }
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 DeathKnight::RegisterChillOfTheGrave(SpellHandlerRegistry& registry)
{
    uint32 rows = RegisterRanks<CheckProcHook>(registry, CHILL_OF_THE_GRAVE_RANKS, &ChillOfTheGraveCheckProc);
    rows += RegisterRanks<AfterCastHook>(registry, CHILL_OF_THE_GRAVE_SPELLS, &ChillOfTheGraveGain);
    return rows;
}
