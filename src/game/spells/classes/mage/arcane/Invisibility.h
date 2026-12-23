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

#ifndef MANGOSSERVER_SPELLS_CLASSES_MAGE_ARCANE_INVISIBILITY_H
#define MANGOSSERVER_SPELLS_CLASSES_MAGE_ARCANE_INVISIBILITY_H

#include "spells/classes/mage/Mage.h"

class AuraHandle;

/**
 * @file Invisibility.h
 * @brief The leaves Invisibility.cpp defines for the files and tests that call them.
 */

namespace Mage
{
    /// The percent of the mage's threat one tick of Invisibility's fade (66) takes from every enemy's list, as
    /// HostileRefManager::addThreatPercent takes it: -10 for 66; 0 for any other spell. Defined in Invisibility.cpp.
    int32 InvisibilityThreatPercent(uint32 spellId);

    /// The speed Invisibility (32612) gives the mage it holds, read from `invisibility`, its holder: Invisibility Speed
    /// (87833) when the holder's third effect (SEE_WHILE_INVISIBLE, 0 in the client's data, which Glyph of
    /// Invisibility's SPELLMOD_EFFECT3 raises to 40) holds an amount above 0; 0, none, otherwise. Defined in
    /// Invisibility.cpp.
    uint32 InvisibilitySpeedFor(AuraHandle const& invisibility);
}

#endif
