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

#ifndef MANGOSSERVER_SPELLS_CLASSES_ROGUE_WEAPONS_H
#define MANGOSSERVER_SPELLS_CLASSES_ROGUE_WEAPONS_H

#include "entities/item/Item.h"
#include "entities/unit/Unit.h"

/**
 * @file Weapons.h
 * @brief What the rogue's scripts ask of the weapons in his hands.
 */

namespace Rogue
{
    /// Whether the weapon `unit` holds in `hand` is a dagger that is not broken and can be used.
    inline bool HoldsDagger(Unit const& unit, WeaponAttackType hand)
    {
        Item const* weapon = unit.GetWeaponForAttack(hand, true, true);
        return weapon && weapon->GetProto()->SubClass == ITEM_SUBCLASS_WEAPON_DAGGER;
    }
}

#endif
