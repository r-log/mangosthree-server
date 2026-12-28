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

#ifndef MANGOSSERVER_SPELLS_CLASSES_HUNTER_PETS_BASICATTACKS_H
#define MANGOSSERVER_SPELLS_CLASSES_HUNTER_PETS_BASICATTACKS_H

#include "Platform/Define.h"

class SpellHandlerRegistry;

/**
 * @file BasicAttacks.h
 * @brief The pet's Basic Attacks Bite, Claw and Smack: the leaves of BasicAttacks.cpp.
 *
 * Each takes a share of the hunter's ranged attack power. Wild Hunt, known by the pet, raises their damage and their
 * cost when the pet has 50 focus or more. Spiked Collar, held by the pet, raises their damage.
 */

namespace Hunter
{
    /// Registers the EffectValue, PowerCost, DamageDone and AfterCast rows of the three attacks.
    uint32 RegisterBasicAttacks(SpellHandlerRegistry& registry);

    /// `talentPercent` when the pet had 50 focus or more before the cast, else 0.
    int32 WildHuntPercent(uint32 focusBefore, int32 talentPercent);

    /// The cost of a Basic Attack: `cost` after its modifiers; from 50 `focus` on, `talentPercent` of the spell's own
    /// `base` cost, truncated, comes on top, so that percents add up; an attack that costs nothing stays free.
    uint32 WildHuntCost(uint32 cost, uint32 base, uint32 focus, int32 talentPercent);
}

#endif
