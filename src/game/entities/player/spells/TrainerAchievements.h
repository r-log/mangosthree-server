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

#ifndef MANGOS_PLAYER_TRAINER_ACHIEVEMENTS_H
#define MANGOS_PLAYER_TRAINER_ACHIEVEMENTS_H

#include "Platform/Define.h"

/**
 * @file TrainerAchievements.h
 * @brief The recipes a trainer teaches only to one who has earned an achievement.
 */
namespace TrainerAchievements
{
    /// The achievement `spellId` asks of a learner of the faction, 0 for none: Wispcloak asks Northrend
    /// Dungeonmaster, Deathchill Cloak the faction's Loremaster of Northrend.
    inline uint32 Required(uint32 spellId, bool horde)
    {
        switch (spellId)
        {
            case 56016:
                return 1288;
            case 56017:
                return horde ? 1360 : 41;
            default:
                return 0;
        }
    }
}

#endif
