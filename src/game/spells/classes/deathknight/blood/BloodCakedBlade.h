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

#ifndef MANGOSSERVER_SPELLS_CLASSES_DEATHKNIGHT_BLOODCAKEDBLADE_H
#define MANGOSSERVER_SPELLS_CLASSES_DEATHKNIGHT_BLOODCAKEDBLADE_H

#include "spells/classes/deathknight/DeathKnight.h"

/**
 * @file BloodCakedBlade.h
 * @brief Blood-Caked Blade: the registration of BloodCakedBlade.cpp.
 *
 * Blood-Caked Blade is a talent of the Unholy tree (49219, 49627 and 49628): with a 10 / 20 / 30 percent chance a
 * landed white swing casts Blood-Caked Strike, 50463 for the main hand and 61895 for the off hand. A strike, Rune
 * Strike too, never starts it. The strike's own damage is in unholy/Diseases.cpp.
 */

namespace DeathKnight
{
    /// Registers the three ranks' on-proc rows on `registry`; answers the rows registered.
    uint32 RegisterBloodCakedBlade(SpellHandlerRegistry& registry);
}

#endif
