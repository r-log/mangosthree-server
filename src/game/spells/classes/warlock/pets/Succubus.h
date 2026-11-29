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

#ifndef MANGOSSERVER_SPELLS_CLASSES_WARLOCK_SUCCUBUS_H
#define MANGOSSERVER_SPELLS_CLASSES_WARLOCK_SUCCUBUS_H

#include "spells/classes/warlock/Warlock.h"

/**
 * @file Succubus.h
 * @brief The Succubus' Seduction (6358) with Glyph of Seduction (56250): the leaves of Succubus.cpp.
 *
 * The 4.3.4 client data's text of Glyph of Seduction reads "Your Succubus's Seduction ability also removes all damage
 * over time effects from the target"; Seduction itself is broken by any damage, so a seduced target that held a periodic
 * damage effect would wake at its next tick. Succubus.cpp registers one row, the aura-apply row of 6358: when the
 * holder has landed on its target and the Succubus' owner holds the glyph, the target loses every holder with a periodic
 * damage aura, whoever cast it.
 */

namespace Warlock
{
    /// Registers the Succubus' row on `registry`: the aura-apply row of 6358; answers 1, the rows registered.
    uint32 RegisterSuccubus(SpellHandlerRegistry& registry);

    /// Whether a Seduction that landed (`landed`, the aura-apply hook's real call) strips the target's damage over time
    /// effects: the Succubus' owner holds Glyph of Seduction (`ownerHoldsGlyph`).
    bool SeductionStripsDamageOverTime(bool landed, bool ownerHoldsGlyph);
}

#endif
