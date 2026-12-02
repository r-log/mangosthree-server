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

#ifndef MANGOSSERVER_SPELLS_CLASSES_MAGE_ARCANE_ARCANESHARED_H
#define MANGOSSERVER_SPELLS_CLASSES_MAGE_ARCANE_ARCANESHARED_H

#include "spells/classes/mage/Mage.h"

/**
 * @file ArcaneShared.h
 * @brief What the Arcane folder's mechanic files share: Arcane Blast's id, which Arcane Blast's buff
 * (ArcaneBlast.cpp) and Nether Vortex (NetherVortex.cpp) both test, and DealsOrTriggersDamage, which ArcaneBlast.cpp
 * defines and ArcanePotency.cpp calls too.
 *
 * The id stands at namespace scope, as it stood in the anonymous namespace of the one file it came from, so both
 * files name it as before; only this folder's files and tests include this header.
 */

uint32 const ARCANE_BLAST = 30451;
namespace Mage
{
    /// Whether `spell` deals damage (Spells::DealsDamage), or a spell one of its effects names as its trigger spell
    /// does, as Arcane Missiles' missile (7268) does for the channel (5143); one level down. Defined in
    /// ArcaneBlast.cpp.
    bool DealsOrTriggersDamage(SpellEntry const& spell);
}

#endif
