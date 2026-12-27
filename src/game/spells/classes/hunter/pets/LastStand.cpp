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
 * @file LastStand.cpp
 * @brief The pet's Last Stand: more maximum health for a while.
 */

#include "spells/classes/hunter/pets/LastStand.h"
#include "entities/unit/Unit.h"
#include "spells/hooks/DummyEffectHook.h"
#include "spells/hooks/Register.h"

namespace
{
    uint32 const LAST_STAND = 53478;
    uint32 const LAST_STAND_HEALTH = 53479;

    /// The unit target, the pet itself, takes 53479 at 30% of its maximum health; the effect ends.
    SpellHandlerOutcome<void> LastStand(DummyEffectContext& ctx)
    {
        if (ctx.target)
        {
            int32 const points[MAX_EFFECT_INDEX] = { int32(ctx.target->GetMaxHealth() * 0.3), 0, 0 };
            ctx.CastTriggered(*ctx.target, LAST_STAND_HEALTH, points);
        }
        return SpellHandlerOutcome<void>::Return();
    }
}

uint32 Hunter::RegisterLastStand(SpellHandlerRegistry& registry)
{
    return RegisterScript<DummyEffectHook>(registry, LAST_STAND, &LastStand) ? 1 : 0;
}
