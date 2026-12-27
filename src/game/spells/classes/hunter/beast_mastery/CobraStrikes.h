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

#ifndef MANGOSSERVER_SPELLS_CLASSES_HUNTER_BEAST_MASTERY_COBRASTRIKES_H
#define MANGOSSERVER_SPELLS_CLASSES_HUNTER_BEAST_MASTERY_COBRASTRIKES_H

#include "Platform/Define.h"

class SpellHandlerRegistry;
class Unit;

/**
 * @file CobraStrikes.h
 * @brief Cobra Strikes: the pet's next two Basic Attacks are critical: the leaves of CobraStrikes.cpp.
 *
 * The buff (53257) is a critical chance modifier the hunter holds and his pet reads. It has stacks and no charges,
 * and a pet's cast drops nothing of its owner's, so the Basic Attacks take a stack off themselves.
 */

namespace Hunter
{
    /// A Basic Attack of his pet was made: one stack of Cobra Strikes goes, the aura with the last.
    void SpendCobraStrike(Unit& hunter);

    /// Registers the AuraApply row of the buff on `registry`; answers 1, the rows registered.
    uint32 RegisterCobraStrikes(SpellHandlerRegistry& registry);
}

#endif
