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

#ifndef MANGOSSERVER_SPELLS_CLASSES_HUNTER_BEAST_MASTERY_FOCUSFIRE_H
#define MANGOSSERVER_SPELLS_CLASSES_HUNTER_BEAST_MASTERY_FOCUSFIRE_H

#include "Platform/Define.h"
#include "data/dbc/SharedDefines.h"

class SpellHandlerRegistry;
class Unit;

/**
 * @file FocusFire.h
 * @brief Focus Fire (82692): the leaves of FocusFire.cpp.
 *
 * The client's text: "Consumes your pet's Frenzy Effect stack, restoring $s2 Focus to your pet and increasing your
 * ranged haste by $s1% for each Frenzy Effect stack consumed."
 */

namespace Hunter
{
    /// Focus Fire's cast: no living pet, then a pet without Frenzy.
    SpellCastResult FocusFireRefusal(bool livingPet, uint32 frenzyStacks);

    /// The pet has just taken a stack of Frenzy: at the last one the hunter who knows Focus Fire gets its light (88843).
    void LightFocusFire(Unit& pet);

    /// Registers Focus Fire's rows on `registry`; answers 4, the rows registered.
    uint32 RegisterFocusFire(SpellHandlerRegistry& registry);
}

#endif
