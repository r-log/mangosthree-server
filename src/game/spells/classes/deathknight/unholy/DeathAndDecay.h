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

#ifndef MANGOSSERVER_SPELLS_CLASSES_DEATHKNIGHT_DEATHANDDECAY_H
#define MANGOSSERVER_SPELLS_CLASSES_DEATHKNIGHT_DEATHANDDECAY_H

#include "spells/classes/deathknight/DeathKnight.h"

/**
 * @file DeathAndDecay.h
 * @brief Death and Decay: the ids of DeathAndDecay.cpp.
 *
 * Death and Decay (43265, Unholy skill line) lays an area on the ground (effect 0, a persistent area aura) and puts a
 * dummy aura on the death knight that ticks every second (effect 1). Each tick strikes the enemies at the area with
 * 52212. The strike's value is its own: the client's scaling gives it the base Death and Decay's effect 0 names, and
 * its Spell.dbc coefficient the attack power share. Glyph of Death and Decay (58629) lengthens both auras through the
 * spell's duration modifier.
 */

namespace DeathKnight
{
    /// Registers the tick's row on `registry`; answers 1, the rows registered.
    uint32 RegisterDeathAndDecay(SpellHandlerRegistry& registry);

    /// Death and Decay, and the strike each of its ticks casts at the area's centre.
    uint32 const DEATH_AND_DECAY = 43265;
    uint32 const DEATH_AND_DECAY_STRIKE = 52212;
}

#endif
