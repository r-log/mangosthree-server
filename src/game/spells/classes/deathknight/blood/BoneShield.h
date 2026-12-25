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

#ifndef MANGOSSERVER_SPELLS_CLASSES_DEATHKNIGHT_BONESHIELD_H
#define MANGOSSERVER_SPELLS_CLASSES_DEATHKNIGHT_BONESHIELD_H

#include "spells/classes/deathknight/DeathKnight.h"

/**
 * @file BoneShield.h
 * @brief Bone Shield (49222): the row of BoneShield.cpp.
 *
 * A charge goes only for a direct hit of another unit that left damage after absorbs, at most one every 2 seconds.
 * Which events reach the row (hits taken, not heals, ticks or avoided attacks) is the world's spell_proc_event row.
 * A refused event takes no charge, and the damage reduction stays as long as the buff does.
 */

namespace DeathKnight
{
    /// Registers the check-proc row; answers 1, the rows registered.
    uint32 RegisterBoneShield(SpellHandlerRegistry& registry);
}

#endif
