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

#ifndef MANGOSSERVER_SPELLS_CLASSES_DEATHKNIGHT_NECROTICSTRIKE_H
#define MANGOSSERVER_SPELLS_CLASSES_DEATHKNIGHT_NECROTICSTRIKE_H

#include "spells/classes/deathknight/DeathKnight.h"

/**
 * @file NecroticStrike.h
 * @brief Necrotic Strike (73975): the id and leaf of NecroticStrike.cpp.
 *
 * The strike's first effect (a heal absorb, aura 301) keeps the target from the next healing worth 70 percent of the
 * knight's attack power (the client text: "0.70*AP"), less the target's resilience (the 4.0.6 notes: the absorption
 * "is now reduced by the target's resilience"). A new hit adds to what is left of the knight's own absorb, which was
 * reduced when it was made.
 */

namespace DeathKnight
{
    /// Registers the strike's aura-amount row on `registry`; answers 1, the rows registered.
    uint32 RegisterNecroticStrike(SpellHandlerRegistry& registry);

    uint32 const NECROTIC_STRIKE = 73975;

    /// What a hit brings of its own, before the target's resilience: 70 percent of `attackPower`.
    int32 NecroticStrikeShare(float attackPower);

    /// The absorb a hit leaves: its share less `reduction` (what the target's resilience takes of the share), plus
    /// `left` of the absorb it replaces; neither part goes below 0.
    int32 NecroticStrikeAbsorb(float attackPower, int32 reduction, int32 left);
}

#endif
