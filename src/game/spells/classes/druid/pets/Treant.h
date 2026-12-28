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

#ifndef MANGOSSERVER_SPELLS_CLASSES_DRUID_PETS_TREANT_H
#define MANGOSSERVER_SPELLS_CLASSES_DRUID_PETS_TREANT_H

#include "spells/classes/druid/Druid.h"
#include "spells/classes/shared/GuardianAI.h"

/**
 * @file Treant.h
 * @brief Force of Nature's treants (33831, creature 1964): the leaves of Treant.cpp.
 *
 * Force of Nature makes three guardians of the druid's level for 30 s, with no pet slot and no pet bar. They fight what
 * he fights, hit with his spell hit (the engine's snapshot at the summon), and their attack power follows his spell
 * power while they stand, their swing his melee haste and their crit his nature spell crit. They go when he dies.
 */

namespace Druid
{
    /// The creature Force of Nature makes.
    uint32 const TREANT_ENTRY = 1964;

    /// The name the treant's AI is registered under.
    char const* const TREANT_AI = "DruidTreantAI";

    /// Registers the treant's AI (once); answers 0, it has no row.
    uint32 RegisterTreant(SpellHandlerRegistry& registry);

    /// A treant's attack power for a druid's nature spell power `spellPower`: 932 (by `level` / 85) and 0.57 of it.
    int32 TreantAttackPower(int32 spellPower, uint32 level);

    /// A treant's maximum health at `level`: 23416 at level 85, below it by `level` / 85.
    uint32 TreantHealth(uint32 level);

    /// The numbers a treant of `level` takes of a druid with the nature spell power `spellPower`.
    Shared::GuardianNumbers TreantNumbers(int32 spellPower, uint32 level);
}

#endif
