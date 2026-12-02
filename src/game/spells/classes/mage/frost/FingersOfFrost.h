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

#ifndef MANGOSSERVER_SPELLS_CLASSES_MAGE_FROST_FINGERSOFFROST_H
#define MANGOSSERVER_SPELLS_CLASSES_MAGE_FROST_FINGERSOFFROST_H

#include "spells/classes/mage/Mage.h"

/**
 * @file FingersOfFrost.h
 * @brief The leaves FingersOfFrost.cpp defines for the files and tests that call them.
 */

namespace Mage
{
    /// Whether Fingers of Frost and Brain Freeze refuse a proc of `procSpellId` although its class bit passes the
    /// talents' rows, Fingers of Frost's at the spell's hit and Brain Freeze's at the end of its cast: Frost Armor's
    /// Chilled (7321) and the Frostfire Orb's first-rank hit (95969). Defined in FingersOfFrost.cpp.
    bool RefusesChillSource(uint32 procSpellId);

    /// Takes one charge of Fingers of Frost off `mage`: one stack fewer, the buff removed at none. Answers whether he
    /// held the buff. Defined in FingersOfFrost.cpp.
    bool UseFingersCharge(Unit& mage);
}

#endif
