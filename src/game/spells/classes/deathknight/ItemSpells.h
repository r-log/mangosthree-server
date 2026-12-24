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

#ifndef MANGOSSERVER_SPELLS_CLASSES_DEATHKNIGHT_ITEMSPELLS_H
#define MANGOSSERVER_SPELLS_CLASSES_DEATHKNIGHT_ITEMSPELLS_H

#include "spells/classes/deathknight/DeathKnight.h"

/**
 * @file ItemSpells.h
 * @brief The death knight's item set bonuses with a script.
 *
 * 70656, the melee four piece bonus of tier 10: "Whenever all your runes are on cooldown, you gain 3% increased damage"
 * (70657). The script follows that text: any ability the client's proc flags let through, with no rune ready. The
 * effect's class mask is not asked; the client's chance stays.
 */

namespace DeathKnight
{
    /// Registers the check-proc row; answers 1, the rows registered.
    uint32 RegisterItemSpells(SpellHandlerRegistry& registry);

    uint32 const TIER_10_MELEE_4P = 70656;
}

#endif
