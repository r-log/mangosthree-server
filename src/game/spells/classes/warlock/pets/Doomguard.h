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

#ifndef MANGOSSERVER_SPELLS_CLASSES_WARLOCK_DOOMGUARD_H
#define MANGOSSERVER_SPELLS_CLASSES_WARLOCK_DOOMGUARD_H

#include "spells/classes/warlock/Warlock.h"

/**
 * @file Doomguard.h
 * @brief The Doomguard (creature 11859, the guardian Summon Doomguard 60478 makes): the leaf of Doomguard.cpp.
 *
 * Doomguard.cpp registers DoomguardAI, the creature_template's AIName of 11859 (DB-W2's world update, which also takes
 * the old EventAI row, Cripple, away). It attacks as the Infernal does (BaneGuardianAI) and casts Doom Bolt (85692, a
 * Shadow bolt at 30 yards, 3.0 s at level 20 and above: SpellScaling 629 of the 4.3.4 client data, which the engine
 * reads for a caster with a pet's guid; the 1.7 s of its cast time index 90 is the level 1 value) at its victim whenever
 * it is not casting.
 */

namespace Warlock
{
    /// Registers the Doomguard's AI, DoomguardAI, in the creature AI registry; answers 0, the rows registered (it has
    /// no spell row).
    uint32 RegisterDoomguard(SpellHandlerRegistry& registry);

    /// Whether the Doomguard casts Doom Bolt at its victim now: it is not casting (`casting`) and the victim is within
    /// the spell's range, in line of sight (`inRange`).
    bool DoomguardCastsDoomBolt(bool casting, bool inRange);
}

#endif
