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

#ifndef MANGOS_H_RUNESERVICE
#define MANGOS_H_RUNESERVICE

#include "Platform/Define.h"
#include "data/dbc/SharedDefines.h"

class Player;
class RuneMgr;
class Unit;

/// The runes of a unit, for code that holds no character: a death knight has them, every other unit has none.
namespace Runes
{
    /// `unit` as the death knight whose runes these are; NULL for any other unit.
    Player* KnightOf(Unit& unit);
    /// The runes the last ability of `unit` that paid runes spent, of the base types in `baseTypes` (1 << RuneType),
    /// become death runes: call it from the paying strike only. How many did; a death rune already, kept now past its
    /// aura, is not counted. 0 for a unit without runes.
    uint32 ConvertSpent(Unit& unit, uint32 baseTypes);
    /// One rune at random among those that wait behind their pair becomes ready, and the client is told. False when
    /// none waits.
    bool ReadyQueuedRune(Unit& unit);
    /// Whether `unit` is a death knight none of whose runes is ready.
    bool AllOnCooldown(Unit const& unit);
    /// The death runes of `unit`, ready or not; 0 for a unit without runes.
    uint32 DeathRunes(Unit const& unit);
    /// Whether every rune place of base type `base` is on cooldown, whatever rune stands there now.
    bool PlacesOnCooldown(RuneMgr const& runes, RuneType base);
    /// PlacesOnCooldown of the runes of `unit`. False for a unit that has no runes.
    bool PlacesOnCooldown(Unit const& unit, RuneType base);
}

#endif
