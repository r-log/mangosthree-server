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

#ifndef MANGOSSERVER_SPELLS_CLASSES_MAGE_ITEMSPELLS_H
#define MANGOSSERVER_SPELLS_CLASSES_MAGE_ITEMSPELLS_H

#include "spells/classes/mage/Mage.h"

/**
 * @file ItemSpells.h
 * @brief The mage's item spells, those that no spell line or talent teaches: the leaf of ItemSpells.cpp.
 *
 * The rows ItemSpells.cpp registers: the removal of the set bonus Quad Core (70748), which takes its haste buff
 * (70747) with it, and two proc auras of items: the Scarab Brooch's Persistent Shield (26467), a
 * proc-trigger aura whose proc on a heal casts a shield (26470) at the unit healed for 15% of the heal, and Val'anyr's
 * Blessing of Ancient Kings (64411), a dummy aura whose proc, on a heal or a positive periodic effect, casts a shield
 * (64413) at the unit healed for 15% of the amount. Any class may hold either.
 */

namespace Mage
{
    /// Registers the item spells' rows on `registry`: the on-proc rows of 26467 and 64411 and the aura-remove row of
    /// 70748; answers 3, the rows registered.
    uint32 RegisterItemSpells(SpellHandlerRegistry& registry);
}

#endif
