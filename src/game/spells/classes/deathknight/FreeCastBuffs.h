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

#ifndef MANGOSSERVER_SPELLS_CLASSES_DEATHKNIGHT_FREECASTBUFFS_H
#define MANGOSSERVER_SPELLS_CLASSES_DEATHKNIGHT_FREECASTBUFFS_H

#include "spells/classes/deathknight/DeathKnight.h"

/**
 * @file FreeCastBuffs.h
 * @brief The buffs of one charge that make a spell free: what FreeCastBuffs.cpp registers and its leaf.
 *
 * Freezing Fog (59052: Howling Blast), Crimson Scourge (81141: Blood Boil) and Will of the Necropolis (96171: Rune
 * Tap) each hold a cost modifier with one charge, which the end of a cast spends. Their class masks name the spell
 * they free, but the engine's mask test lets every spell with no class options through (a racial, an enchant's or an
 * item's buff), so such a cast's end would spend the charge. A check-proc row on each refuses those casts.
 */

namespace DeathKnight
{
    /// Registers the three buffs' check-proc rows on `registry`; answers 3, the rows registered.
    uint32 RegisterFreeCastBuffs(SpellHandlerRegistry& registry);

    /// Whether an event of `procSpell` (NULL: a melee event) may spend a free cast's charge: false for a spell with no
    /// class options.
    bool FreeCastSpendsOn(SpellEntry const* procSpell);
}

#endif
