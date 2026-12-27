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
 * @file FeedingFrenzy.cpp
 * @brief The pet talent Feeding Frenzy: more damage against a victim low on health.
 */

#include "spells/classes/hunter/pets/FeedingFrenzy.h"
#include "data/dbc/DBCStructure.h"
#include "entities/unit/Unit.h"
#include "spells/hooks/PeriodicTickHook.h"
#include "spells/hooks/Register.h"

namespace
{
    uint32 const FEEDING_FRENZY_RANK_1 = 53511;
    uint32 const FEEDING_FRENZY_RANK_2 = 53512;

    /// Below this share of the victim's maximum health, in percent.
    uint32 const FEEDING_FRENZY_HEALTH = 35;

    /// Each tick of the pet's talent aura: with its victim low, the pet casts its rank's damage buff on itself.
    SpellHandlerOutcome<void> FeedingFrenzyTick(PeriodicTickContext& ctx)
    {
        Unit* victim = ctx.target.getVictim();
        if (victim && uint64(victim->GetHealth()) * 100 < uint64(victim->GetMaxHealth()) * FEEDING_FRENZY_HEALTH)
        {
            ctx.CastTriggeredByAura(ctx.target, ctx.spell.ID == FEEDING_FRENZY_RANK_1 ? 60096 : 60097);
        }
        return SpellHandlerOutcome<void>::Return();
    }
}

uint32 Hunter::RegisterFeedingFrenzy(SpellHandlerRegistry& registry)
{
    static uint32 const ranks[] = { FEEDING_FRENZY_RANK_1, FEEDING_FRENZY_RANK_2 };
    return RegisterRanks<PeriodicTickHook>(registry, ranks, &FeedingFrenzyTick);
}
