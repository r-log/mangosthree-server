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

#ifndef MANGOSSERVER_SPELLS_CLASSES_WARLOCK_ITEMSPELLS_H
#define MANGOSSERVER_SPELLS_CLASSES_WARLOCK_ITEMSPELLS_H

#include "spells/classes/warlock/Warlock.h"

/**
 * @file ItemSpells.h
 * @brief The warlock's item spells, those of the warlock's spell family that no spell line teaches: the leaf of
 * ItemSpells.cpp.
 *
 * The client's text of Cheat Death (28845) reads "When your health drops below 20%, for the next 5 seconds healing spells
 * cast on you help you to Cheat Death, increasing healing done to you by up to $28846s1": a proc effect of the warlock's
 * family that no spell line and no talent holds, whose trigger spell is 28846 (a healing aura on the wearer of the item
 * that casts it), with every damage taken as its proc flags and a chance of 100. ItemSpells.cpp registers the row that
 * decides which of those events cast it.
 */

namespace Warlock
{
    /// Registers the item spells' rows on `registry`: the check-proc row of 28845; answers 1, the rows registered.
    uint32 RegisterItemSpells(SpellHandlerRegistry& registry);

    /// Whether a hit of `damage` takes a unit of `health` of `maxHealth` from at or above a fifth of its maximum health to
    /// below it (`health` is what it has before the hit): `health` is at least maxHealth / 5 (the fraction cut off) and
    /// `health` less `damage` is below it.
    bool CheatDeathTakes(uint32 health, uint32 maxHealth, uint32 damage);
}

#endif
