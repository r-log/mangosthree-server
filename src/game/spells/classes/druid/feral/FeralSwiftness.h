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

#ifndef MANGOSSERVER_SPELLS_CLASSES_DRUID_FERAL_FERALSWIFTNESS_H
#define MANGOSSERVER_SPELLS_CLASSES_DRUID_FERAL_FERALSWIFTNESS_H

#include "spells/classes/druid/Druid.h"

class Unit;

/**
 * @file FeralSwiftness.h
 * @brief Feral Swiftness (17002, 24866): Dash and Stampeding Roar take snares and roots off those they speed up, at
 * the talent's chance. The client's spell for that is 97985. The Roar of Cat Form (77764) triggers it at each unit it
 * reaches; Dash (1850) and the Roar of Bear Form (77761) hold no such effect, so it is cast beside them.
 */

namespace Druid
{
    /// The rows of 97985, 1850 and 77761; answers 3.
    uint32 RegisterFeralSwiftness(SpellHandlerRegistry& registry);

    /// The rank of Feral Swiftness the druid knows: 24866, 17002 or 0. It is asked of the spell book: the passive's
    /// aura is one of Cat Form alone, and the talent's other half works in Bear Form too.
    uint32 SwiftnessKnown(Unit const& druid);
}

#endif
