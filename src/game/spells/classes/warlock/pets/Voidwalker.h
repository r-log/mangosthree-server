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

#ifndef MANGOSSERVER_SPELLS_CLASSES_WARLOCK_VOIDWALKER_H
#define MANGOSSERVER_SPELLS_CLASSES_WARLOCK_VOIDWALKER_H

#include "spells/classes/warlock/Warlock.h"

/**
 * @file Voidwalker.h
 * @brief What the Voidwalker casts: the leaf of Voidwalker.cpp.
 *
 * The client's text of Consume Shadows (17767) reads "The Voidwalker consumes nearby shadows to bolster its form,
 * recovering $o1% health and mana over $d and greatly increasing stealth detection to all nearby friendly targets within
 * $54501a yards": the channel's three effects are a heal and an energize every 2 seconds (the first and the third) and
 * a proc effect, whose trigger spell is the stealth detection of 54501, an area aura on the Voidwalker's friends. The
 * world's proc row of 17767 takes the periodic heals the Voidwalker takes, so that the proc effect is reached at each tick;
 * Voidwalker.cpp registers one row, the check-proc row of 17767, which lets only the first tick through, so that the
 * stealth detection is cast once and not at each of the three ticks.
 */

namespace Warlock
{
    /// Registers the Voidwalker's row on `registry`: the check-proc row of 17767; answers 1, the rows registered.
    uint32 RegisterVoidwalker(SpellHandlerRegistry& registry);

    /// Whether the proc of Consume Shadows at its tick number `ticks` (the first tick reads 1) casts the stealth
    /// detection: the first tick only.
    bool ConsumeShadowsTakes(uint32 ticks);
}

#endif
