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

#include "combat/PetOwnerShare.h"
#include "entities/unit/Unit.h"

namespace
{
    /// The Water Elemental (creature 510).
    constexpr uint32 ENTRY_WATER_ELEMENTAL = 510;

    constexpr Combat::PetOwnerShare WATER_ELEMENTAL_SHARE = { 0.531632, 0.5 };

    /// The Risen Ghoul (creature 26125).
    constexpr uint32 ENTRY_RISEN_GHOUL = 26125;
}

Combat::PetOwnerShare const* Combat::PetOwnerShareOf(uint32 creatureEntry)
{
    return creatureEntry == ENTRY_WATER_ELEMENTAL ? &WATER_ELEMENTAL_SHARE : nullptr;
}

uint32 Combat::PetMaxFromOwner(uint32 base, uint32 ownerMaximum, double share)
{
    if (share <= 0.0)
    {
        return base;
    }
    return base + uint32(share * double(ownerMaximum));
}

bool Combat::PetFollowsOwnerByPassives(uint32 creatureEntry)
{
    return creatureEntry == ENTRY_RISEN_GHOUL;
}

float Combat::PetHealthPerStamina(uint32 creatureEntry, bool huntersPet)
{
    return creatureEntry == ENTRY_RISEN_GHOUL || huntersPet ? 14.0f : 10.0f;
}

uint32 Combat::PetHealthKept(uint32 health, uint32 oldMax, uint32 newMax)
{
    if (health >= oldMax)
    {
        return newMax;
    }
    uint32 const kept = uint32(uint64(health) * newMax / oldMax);
    return kept ? kept : 1;
}

float Combat::MeleeHasteFactor(Unit const& unit)
{
    float const hasted = unit.GetFloatValue(UNIT_FIELD_BASEATTACKTIME);
    uint32 const plain = unit.GetAttackTime(BASE_ATTACK);
    return plain && hasted > 0.0f ? hasted / float(plain) : 1.0f;
}
