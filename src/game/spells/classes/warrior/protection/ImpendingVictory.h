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

#ifndef MANGOSSERVER_SPELLS_CLASSES_WARRIOR_IMPENDINGVICTORY_H
#define MANGOSSERVER_SPELLS_CLASSES_WARRIOR_IMPENDINGVICTORY_H

#include "spells/classes/warrior/Warrior.h"

/**
 * @file ImpendingVictory.h
 * @brief Impending Victory's trigger from Devastate at low health: the leaves of ImpendingVictory.cpp.
 *
 * The 4.3.4 client's text of Impending Victory (80128, 80129) reads "Using Devastate on a target with 20% or less
 * health has a $h% chance to allow the use of Victory Rush but that Victory Rush only heals for $s1% of your health."
 * The ranks hold a proc-trigger aura (proc flags 16, the successful melee ability hit, with chance 25 and 50 and the
 * 5 of the first effect) that casts Victorious (82368), whose aura state lets Victory Rush be cast.
 * ImpendingVictory.cpp registers one row for each rank, at the check-proc hook: an event is refused unless it is
 * Devastate's (20243) and its target holds at most IMPENDING_VICTORY_HEALTH_PERCENT of its maximum health before the
 * hit's damage is dealt (the check runs before the damage), and every other event that fits goes on to the engine's own
 * tests. The engine draws the chance before it runs the check, so every melee special draws, a refused one too. The
 * heal's 5 is read by Victory Rush's row (fury/VictoryRush.cpp).
 */

namespace Warrior
{
    /// Registers the check-proc rows of Impending Victory's two ranks on `registry`; answers the rows registered (2).
    uint32 RegisterImpendingVictory(SpellHandlerRegistry& registry);

    /// Impending Victory, ranks 1 and 2.
    uint32 const IMPENDING_VICTORY_RANK_1 = 80128;
    uint32 const IMPENDING_VICTORY_RANK_2 = 80129;

    /// The Victorious (aura state Victory Rush) that Impending Victory casts.
    uint32 const IMPENDING_VICTORIOUS = 82368;

    /// The most health, in percent of its maximum, a target holds for Devastate to open Victory Rush: the text's 20.
    uint32 const IMPENDING_VICTORY_HEALTH_PERCENT = 20;

    /// Whether a target of `health` out of `maxHealth` is at most IMPENDING_VICTORY_HEALTH_PERCENT percent of it; false
    /// for a maximum of 0.
    bool ImpendingVictoryOpens(uint32 health, uint32 maxHealth);
}

#endif
