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

#ifndef MANGOSSERVER_SPELLS_CLASSES_WARLOCK_SOULFIRE_H
#define MANGOSSERVER_SPELLS_CLASSES_WARLOCK_SOULFIRE_H

#include "spells/classes/warlock/Warlock.h"

/**
 * @file SoulFire.h
 * @brief Soul Fire (6353) and the Soulburn it uses up: the leaves of SoulFire.cpp.
 *
 * The client's text reads "Soulburn: Instant cast": Soulburn's first effect takes the whole cast time off Soul Fire,
 * and the cast uses Soulburn up (the retail 4.3.4 sniff, build 15595, 2012-05-28, packets 182484 to 182486: Soulburn
 * gone in the update that starts an instant Soul Fire). With Empowered Imp held too, Soulburn stays: the buff alone
 * makes the cast instant. A Soul Fire that took a cast time leaves Empowered Imp on the warlock. SoulFire.cpp
 * registers the cast-start row of 6353 and the check-proc row of 47283.
 * The Destruction wave adds Soul Fire's other rows to this file.
 */

namespace Warlock
{
    /// Registers Soul Fire's rows on `registry`: the cast-start row of 6353 and the check-proc row of Empowered Imp
    /// (47283); answers 2, the rows registered.
    uint32 RegisterSoulFire(SpellHandlerRegistry& registry);
}

#endif
