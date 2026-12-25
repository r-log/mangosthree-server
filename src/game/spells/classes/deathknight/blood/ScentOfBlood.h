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

#ifndef MANGOSSERVER_SPELLS_CLASSES_DEATHKNIGHT_SCENTOFBLOOD_H
#define MANGOSSERVER_SPELLS_CLASSES_DEATHKNIGHT_SCENTOFBLOOD_H

#include "spells/classes/deathknight/DeathKnight.h"

/**
 * @file ScentOfBlood.h
 * @brief Scent of Blood: the ids and leaves of ScentOfBlood.cpp.
 *
 * Scent of Blood is a talent of the Blood tree (tab 398, talent 1948: 49004, 49508 and 49509). Each rank has a 15
 * percent chance, when the death knight dodges, parries or is hit, to cast the buff 50421 ("the next successful melee
 * attack will generate 10 runic power", 3 stacks, 20 s). The buff's own effect is a proc trigger of the spell 1206,
 * which the 4.3.4 client data does not hold, so the engine's trigger path has nothing to cast. ScentOfBlood.cpp
 * registers one on-proc row on the buff that does what the buff says: its next proc casts Scent of Blood's energize
 * (50422: 10 runic power) at the death knight and takes one stack off the buff, the last one the buff itself.
 *
 * The talent's ranks have a check-proc row each: the buff comes from a dodge, a parry or a hit that left damage, at
 * most once every half second. The world's spell_proc_event rows let dodges and parries reach it.
 */

namespace DeathKnight
{
    /// Registers the ranks' check-proc rows and the buff's on-proc row on `registry`; answers 4, the rows
    /// registered.
    uint32 RegisterScentOfBlood(SpellHandlerRegistry& registry);

    /// The buff a rank of the talent casts, and the energize its proc casts at the death knight: 10 runic power.
    uint32 const SCENT_OF_BLOOD_BUFF = 50421;
    uint32 const SCENT_OF_BLOOD_POWER = 50422;
}

#endif
