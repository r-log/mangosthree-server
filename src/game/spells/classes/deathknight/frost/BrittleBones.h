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

#ifndef MANGOSSERVER_SPELLS_CLASSES_DEATHKNIGHT_BRITTLEBONES_H
#define MANGOSSERVER_SPELLS_CLASSES_DEATHKNIGHT_BRITTLEBONES_H

#include "spells/classes/deathknight/DeathKnight.h"

/**
 * @file BrittleBones.h
 * @brief Brittle Bones: the ids of BrittleBones.cpp.
 *
 * The talent (81327, 81328) puts its debuff (81325, 81326) on a unit its knight's Frost Fever lands on, by its own
 * add-target-trigger aura. The debuff has no duration: BrittleBones.cpp ends it with that knight's Frost Fever, however
 * the fever ends, and passes it to another knight of the talent whose Frost Fever is still on the unit. A unit holds one
 * of the debuffs: a second knight's replaces the first's (both debuffs have one icon), so the two never add up.
 */

namespace DeathKnight
{
    /// Registers Frost Fever's aura-remove row on `registry`; answers 1, the rows registered.
    uint32 RegisterBrittleBones(SpellHandlerRegistry& registry);

    /// The talent's ranks and the debuff each rank puts on the fevered unit.
    uint32 const BRITTLE_BONES_RANK_1 = 81327;
    uint32 const BRITTLE_BONES_RANK_2 = 81328;
    uint32 const BRITTLE_BONES_DEBUFF_1 = 81325;
    uint32 const BRITTLE_BONES_DEBUFF_2 = 81326;
}

#endif
