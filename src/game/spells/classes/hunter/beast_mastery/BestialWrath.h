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

#ifndef MANGOSSERVER_SPELLS_CLASSES_HUNTER_BEAST_MASTERY_BESTIALWRATH_H
#define MANGOSSERVER_SPELLS_CLASSES_HUNTER_BEAST_MASTERY_BESTIALWRATH_H

#include "Platform/Define.h"

#include <vector>

class SpellHandlerRegistry;

/**
 * @file BestialWrath.h
 * @brief Bestial Wrath (19574) on the hunter's pet and The Beast Within (34692): the leaves of BestialWrath.cpp.
 *
 * The client's aura holds the stun immunity alone; the text says that the beast cannot be stopped unless killed. The
 * Beast Within's text: the hunter "also goes into a rage" (34471), and 70029 removes all movement impairing effects and
 * all effects which cause loss of control from him once.
 */

namespace Hunter
{
    /// The mechanics Bestial Wrath's pet is immune to: the engine's list of a spell that frees of all movement and
    /// control loss (IMMUNE_TO_MOVEMENT_IMPAIRMENT_AND_LOSS_CONTROL_MASK), each once, ascending.
    std::vector<uint32> BestialWrathMechanics();
    /// Registers Bestial Wrath's AuraApply and AuraRemove rows on `registry`; answers 2, the rows registered.
    uint32 RegisterBestialWrath(SpellHandlerRegistry& registry);
}

#endif
