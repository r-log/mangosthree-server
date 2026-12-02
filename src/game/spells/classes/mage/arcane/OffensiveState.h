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

#ifndef MANGOSSERVER_SPELLS_CLASSES_MAGE_ARCANE_OFFENSIVESTATE_H
#define MANGOSSERVER_SPELLS_CLASSES_MAGE_ARCANE_OFFENSIVESTATE_H

#include "spells/classes/mage/Mage.h"

/**
 * @file OffensiveState.h
 * @brief The leaves OffensiveState.cpp defines for the files and tests that call them.
 */

namespace Mage
{
    /// Whether Offensive State (79684) refuses to roll for an event of `procSpellId`: Arcane Missiles (5143) and its
    /// missiles (7268), so the channel never brings Arcane Missiles! (79683) back; and the chills and freezes the
    /// mage's auras and his ring cast for him, whose cast ends are his and harmful: Frost Armor's Chilled (7321), Ice
    /// Shards' Chilled (12484, 12485), Piercing Chill's chill (83154) and Ring of Frost's freeze (82691); and the
    /// debuffs his spells put on himself, whose cast ends are his and harmful too: Arcane Blast's buff (36032) and Ice
    /// Block's Hypothermia (41425). Defined in OffensiveState.cpp.
    bool OffensiveStateRefuses(uint32 procSpellId);

    /// Whether a mage's talents stop Arcane Missiles! (79683) from coming: he holds Hot Streak (44445) or a rank of
    /// Brain Freeze (44546, 44548, 44549), whose texts say "Your spells no longer trigger Arcane Missiles". Defined in
    /// OffensiveState.cpp.
    bool SuppressesArcaneMissiles(Unit const& mage);
}

#endif
