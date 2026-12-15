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

#ifndef MANGOSSERVER_SPELLS_CLASSES_WARRIOR_SWORDANDBOARD_H
#define MANGOSSERVER_SPELLS_CLASSES_WARRIOR_SWORDANDBOARD_H

#include "spells/classes/warrior/Warrior.h"

/**
 * @file SwordAndBoard.h
 * @brief Sword and Board's Shield Slam reset: the leaves of SwordAndBoard.cpp.
 *
 * Sword and Board (46951, 46952, 46953) casts 50227 on the warrior when a Revenge or a Devastate hits (chance 10, 20,
 * 30; the proc row names no cooldown). 50227 makes his next Shield Slam cost nothing (its spell modifier, one charge,
 * 5 seconds), and the talent's text has the proc reset Shield Slam's cooldown too. SwordAndBoard.cpp registers one row,
 * at the aura-apply hook of 50227: at the real apply, the cooldown of Shield Slam's category (the client data) is ended
 * for a player.
 */

namespace Warrior
{
    /// Registers the aura-apply row of 50227 on `registry`; answers the rows registered (1).
    uint32 RegisterSwordAndBoard(SpellHandlerRegistry& registry);

    /// The buff Sword and Board casts on the warrior.
    uint32 const SWORD_AND_BOARD_BUFF = 50227;

    /// Shield Slam, whose category cooldown the buff's apply ends.
    uint32 const SHIELD_SLAM = 23922;
}

#endif
