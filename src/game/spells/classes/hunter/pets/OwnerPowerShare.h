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

#ifndef MANGOSSERVER_SPELLS_CLASSES_HUNTER_PETS_OWNERPOWERSHARE_H
#define MANGOSSERVER_SPELLS_CLASSES_HUNTER_PETS_OWNERPOWERSHARE_H

#include "Platform/Define.h"

class SpellHandlerRegistry;
class Unit;

/**
 * @file OwnerPowerShare.h
 * @brief The pet abilities that take a share of the hunter's ranged attack power: the leaves of OwnerPowerShare.cpp.
 *
 * The client's spell texts give the shares (their $RAP terms) and name the hunter's ranged attack power alone. That
 * the pet's own attack power multiplier applies to the share too is a choice made here: Rabid and Call of the Wild
 * then count for these abilities.
 */

namespace Hunter
{
    /// Registers the EffectValue rows of the direct effects and the AuraAmount row of Spirit Mend's heal over time.
    uint32 RegisterOwnerPowerShare(SpellHandlerRegistry& registry);

    /// The part `share` of `rangedPower` adds, with the pet's multiplier (1 for none), truncated.
    int32 OwnerPowerPart(float share, float rangedPower, float petMultiplier);

    /// The hunter whose pet `unit` is; NULL for any other unit.
    Unit* HunterOfPet(Unit const& unit);

    /// OwnerPowerPart of `share` for `pet` and its `hunter`, as both are now.
    int32 PetPowerPart(float share, Unit const& pet, Unit const& hunter);
}

#endif
