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

#ifndef MANGOSSERVER_SPELLS_CLASSES_DRUID_PETS_BURNINGTREANT_H
#define MANGOSSERVER_SPELLS_CLASSES_DRUID_PETS_BURNINGTREANT_H

#include "spells/classes/druid/Druid.h"

/**
 * @file BurningTreant.h
 * @brief The Burning Treant of the balance druid's tier 12, two pieces (99019, 99035, creature 53432).
 *
 * 99019 casts 99035, which makes the treant a guardian of the druid for 15 s. It assists him, never swings and casts
 * Fireseed (99026) again and again.
 */

namespace Druid
{
    /// The creature 99035 makes.
    uint32 const BURNING_TREANT_ENTRY = 53432;

    /// The name the Burning Treant's AI is registered under.
    char const* const BURNING_TREANT_AI = "DruidBurningTreantAI";

    /// Registers the Burning Treant's AI (once); answers 0, it has no row.
    uint32 RegisterBurningTreant(SpellHandlerRegistry& registry);
}

#endif
