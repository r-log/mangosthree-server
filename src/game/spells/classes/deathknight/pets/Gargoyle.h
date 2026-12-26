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

#ifndef MANGOSSERVER_SPELLS_CLASSES_DEATHKNIGHT_GARGOYLE_H
#define MANGOSSERVER_SPELLS_CLASSES_DEATHKNIGHT_GARGOYLE_H

#include "spells/classes/deathknight/DeathKnight.h"
#include "spells/classes/shared/GuardianAI.h"

/**
 * @file Gargoyle.h
 * @brief Summon Gargoyle's gargoyle: the leaves of Gargoyle.cpp.
 *
 * Summon Gargoyle (49206) summons a gargoyle (creature 27829) and puts an aura on the unit it is cast at. The gargoyle
 * stays 30 s and only casts: from 4 s after the summon it casts Gargoyle Strike (51963) at that unit until it dies,
 * then at its master's victim. At the summon it takes the knight's attack power, melee haste and melee critical chance.
 */

namespace DeathKnight
{
    /// Registers the gargoyle's AI (once); answers 0, it has no row.
    uint32 RegisterGargoyle(SpellHandlerRegistry& registry);

    /// The gargoyle's cast speed for the master's melee haste `factor` (hasted over plain swing time, 1.0 with no
    /// haste): the factor, but no less than 0.75, so that its 2 s cast takes no less than 1.5 s, and no more than 1, so
    /// that a slow on the master's attack speed does not slow it.
    float GargoyleCastSpeed(float factor);

    /// The creature Summon Gargoyle makes.
    uint32 const GARGOYLE_ENTRY = 27829;

    /// The name the gargoyle's AI is registered under.
    char const* const GARGOYLE_AI = "DeathKnightGargoyleAI";
}

#endif
