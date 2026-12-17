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

#ifndef MANGOSSERVER_SPELLS_CLASSES_PALADIN_HOLY_LAYONHANDS_H
#define MANGOSSERVER_SPELLS_CLASSES_PALADIN_HOLY_LAYONHANDS_H

#include "spells/classes/paladin/Paladin.h"

/**
 * @file LayOnHands.h
 * @brief Lay on Hands (633, Holy): the leaf of LayOnHands.cpp.
 *
 * LayOnHands.cpp registers a pre-hit row on 633 that places Forbearance and its companion aura on the unit the spell
 * hits (Paladin::PlaceForbearance), the paladin or the friend he cast it at. The client's text reads "Causes
 * Forbearance for $25771d", and the spell's data refuses the cast at a unit that holds the companion aura (61988).
 *
 * It registers an after-cast row on 633 for Glyph of Divinity (54939): "When you use Lay on Hands, you also gain 10% of
 * your maximum mana". Once the cast is over, a paladin who holds the glyph casts 54986, an energize of a percent of the
 * maximum mana, at himself with the percent the glyph's effect holds. The glyph's own effect is a dummy, which nothing
 * in the engine reads.
 */

namespace Paladin
{
    /// Registers Lay on Hands' pre-hit row and after-cast row on `registry`; answers 2, the rows registered.
    uint32 RegisterLayOnHands(SpellHandlerRegistry& registry);
}

#endif
