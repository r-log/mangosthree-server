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

#ifndef MANGOSSERVER_SPELLS_CLASSES_SHAMAN_ELEMENTAL_ELEMENTALOVERLOAD_H
#define MANGOSSERVER_SPELLS_CLASSES_SHAMAN_ELEMENTAL_ELEMENTALOVERLOAD_H

#include "spells/classes/shaman/Shaman.h"

/**
 * @file ElementalOverload.h
 * @brief Elemental Overload (77222), the Elemental mastery: the leaves of ElementalOverload.cpp.
 *
 * The mastery's first effect holds its chance in percent, as the player's mastery gives it (the aura's amount). A hit
 * of Lightning Bolt (403), Chain Lightning (421) or Lava Burst (51505) rolls that chance on the unit it struck, and a
 * success casts the spell's overload copy (45284, 45297, 77451) at that unit: the copy is cast for the shaman as a proc
 * of the mastery, at no cost, for 75 percent of the original's damage, and it adds no threat. Chain Lightning rolls on
 * each target it hits, at a third of the chance. ElementalOverload.cpp registers two rows on 77222:
 *  - a check-proc row that admits the hit of the three originals and refuses every other event, the cast ends and the
 *    copies themselves (a copy never makes a copy). The mastery's own mask names only the class bit 0x8000, which the
 *    originals do not hold, so the row answers Return(true) for what it admits;
 *  - an on-proc row on the first effect that rolls the chance and casts the copy; the second effect, a placeholder,
 *    never procs.
 */

namespace Shaman
{
    /// Registers the two rows of Elemental Overload (77222) on `registry`; answers 2, the rows registered.
    uint32 RegisterElementalOverload(SpellHandlerRegistry& registry);

    /// The overload copy of the spell `spellId`: 45284 for Lightning Bolt (403), 45297 for Chain Lightning (421), 77451
    /// for Lava Burst (51505); 0 for any other spell.
    uint32 OverloadCopyOf(uint32 spellId);

    /// The chance in percent that a hit of `spellId` makes a copy, for a mastery whose amount is `amount`: the amount,
    /// and a third of it (rounded down) for Chain Lightning; 0 for a spell with no copy.
    int32 OverloadChance(int32 amount, uint32 spellId);
}

#endif
