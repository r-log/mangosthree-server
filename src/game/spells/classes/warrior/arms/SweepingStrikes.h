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

#ifndef MANGOSSERVER_SPELLS_CLASSES_WARRIOR_SWEEPINGSTRIKES_H
#define MANGOSSERVER_SPELLS_CLASSES_WARRIOR_SWEEPINGSTRIKES_H

#include "spells/classes/warrior/Warrior.h"

/**
 * @file SweepingStrikes.h
 * @brief Sweeping Strikes: the leaves of SweepingStrikes.cpp.
 *
 * The 4.3.4 client's text of Sweeping Strikes (12328) reads "Your melee attacks strike an additional nearby opponent".
 * SweepingStrikes.cpp registers the on-proc row of the aura's first effect: the first hit of a cast that landed on its
 * target casts 12723 on another unfriendly unit close to him with the damage that hit dealt. 12723 takes no crit (its
 * attributes) and no done percents (DamageTables.cpp's DAMAGE_WITHOUT_DONE_BONUS holds it: its damage class is none, and
 * the dealt damage it copies already holds them), so the copy is that damage reduced again by the second unit's armor.
 * A cast that hits several targets copies once.
 */

namespace Warrior
{
    /// Registers the row of the aura on `registry`; answers the rows registered.
    uint32 RegisterSweepingStrikes(SpellHandlerRegistry& registry);

    /// The spell the copy is cast with.
    uint32 const SWEEPING_STRIKES_COPY = 12723;

    /// The earlier copy (Bladestorm's whirlwind carries it too): the copies' own events never start another copy.
    uint32 const SWEEPING_STRIKES_OLD_COPY = 26654;

    /// Whether `procSpellId`, the spell of the proc event (0 for a white swing), is one of the two copies.
    bool IsSweepingStrikesCopy(uint32 procSpellId);

    /// Whether `procSpellId` is a cast of its own that hits one unit inside another cast's hit (Opportunity Strike,
    /// 76858, which Strikes of Opportunity casts from a hit): it copies as the first of its cast and leaves the cast key
    /// alone, so the cast it came from still counts its later targets as the same cast.
    bool SweepingStrikesOwnStrike(uint32 procSpellId);
}

#endif
