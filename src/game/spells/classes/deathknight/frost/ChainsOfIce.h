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

#ifndef MANGOSSERVER_SPELLS_CLASSES_DEATHKNIGHT_CHAINSOFICE_H
#define MANGOSSERVER_SPELLS_CLASSES_DEATHKNIGHT_CHAINSOFICE_H

#include "spells/classes/deathknight/DeathKnight.h"

/**
 * @file ChainsOfIce.h
 * @brief Chains of Ice: the ids and leaf of ChainsOfIce.cpp.
 *
 * Chains of Ice (45524, Frost skill line) slows its target (effect 0) and infects it with Frost Fever. Its damage
 * (effect 2, client base 0) is the Glyph of Chains of Ice's (58620): the glyph adds its value to the effect through a
 * flat modifier, the script adds 0.08 of the death knight's attack power (the client text of 45524), and without the
 * glyph the effect is taken off the hit. Chilblains (50040, 50041) also roots the target (96293, 96294).
 */

namespace DeathKnight
{
    /// Registers the pre-hit and the effect value rows on `registry`; answers 2, the rows registered.
    uint32 RegisterChainsOfIce(SpellHandlerRegistry& registry);

    uint32 const CHAINS_OF_ICE = 45524;
    uint32 const GLYPH_OF_CHAINS_OF_ICE = 58620;
    uint32 const FROST_FEVER = 55095;

    /// Chilblains' ranks and the root each rank adds to Chains of Ice.
    uint32 const CHILBLAINS_RANK_1 = 50040;
    uint32 const CHILBLAINS_RANK_2 = 50041;
    uint32 const CHILBLAINS_ROOT_1 = 96293;
    uint32 const CHILBLAINS_ROOT_2 = 96294;

    /// The attack power share of the glyphed damage: 0.08 of `attackPower`, the client text of 45524.
    int32 ChainsOfIceAttackPowerShare(float attackPower);
}

#endif
