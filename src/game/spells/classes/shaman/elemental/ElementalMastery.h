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

#ifndef MANGOSSERVER_SPELLS_CLASSES_SHAMAN_ELEMENTAL_ELEMENTALMASTERY_H
#define MANGOSSERVER_SPELLS_CLASSES_SHAMAN_ELEMENTAL_ELEMENTALMASTERY_H

#include "spells/classes/shaman/Shaman.h"

/**
 * @file ElementalMastery.h
 * @brief Elemental Mastery (16166): which spells spend its charge: the leaves of ElementalMastery.cpp.
 *
 * Elemental Mastery makes the next cast of a spell of its mask instant and holds one charge. The mask of the data
 * also holds the shocks and Thunderstorm, which ate the charge with no instant gained from it. ElementalMastery.cpp
 * registers one check-proc row on 16166 that goes on to the engine's own checks for Lightning Bolt (403), Chain
 * Lightning (421) and Lava Burst (51505) only, and refuses every other event. It answers Continue for what it admits:
 * a Return(true) would make the holder decided, and the decided path drops the cast-end event where the charge falls.
 */

namespace Shaman
{
    /// Registers Elemental Mastery's check-proc row on `registry`; answers 1, the rows registered.
    uint32 RegisterElementalMastery(SpellHandlerRegistry& registry);

    /// Whether the spell `spellId` spends Elemental Mastery's charge: Lightning Bolt, Chain Lightning or Lava Burst.
    bool ElementalMasterySpends(uint32 spellId);
}

#endif
