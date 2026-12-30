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

#include "Creature.h"
#include "data/records/CreatureRecords.h"

char const* Creature::GetSubName() const
{
    return GetCreatureInfo()->SubName;
}

bool Creature::IsRacialLeader() const
{
    return GetCreatureInfo()->RacialLeader;
}

bool Creature::IsCivilian() const
{
    return (GetCreatureInfo()->ExtraFlags & CREATURE_FLAG_EXTRA_CIVILIAN) != 0;
}

bool Creature::IsGuard() const
{
    return (GetCreatureInfo()->ExtraFlags & CREATURE_FLAG_EXTRA_GUARD) != 0;
}

bool Creature::IsUnkillable() const
{
    return (GetCreatureInfo()->ExtraFlags & CREATURE_FLAG_EXTRA_UNKILLABLE) != 0;
}

bool Creature::IsImmobile() const
{
    return (GetCreatureInfo()->ExtraFlags & CREATURE_FLAG_EXTRA_IMMOBILE) != 0;
}

bool Creature::IsPracticeTarget() const
{
    return (GetCreatureInfo()->ExtraFlags & CREATURE_FLAG_EXTRA_PRACTICE_TARGET) != 0;
}

uint32 Creature::GetCreatureType() const
{
    return GetCreatureInfo()->CreatureType;
}

bool Creature::MayParry() const
{
    return !(GetCreatureInfo()->ExtraFlags & CREATURE_FLAG_EXTRA_NO_PARRY);
}

bool Creature::MayBlock() const
{
    return !(GetCreatureInfo()->ExtraFlags & CREATURE_FLAG_EXTRA_NO_BLOCK);
}

bool Creature::ParryHastensAttack() const
{
    return !(GetCreatureInfo()->ExtraFlags & CREATURE_FLAG_EXTRA_NO_PARRY_HASTEN);
}

bool Creature::GrantsXPAtKill() const
{
    return !IsTotem() && !IsPet() && !(GetCreatureInfo()->ExtraFlags & CREATURE_FLAG_EXTRA_NO_XP_AT_KILL);
}

bool Creature::CanWalk() const
{
    return (GetCreatureInfo()->InhabitType & INHABIT_GROUND) != 0;
}

bool Creature::CanFly() const
{
    return (GetCreatureInfo()->InhabitType & INHABIT_AIR) || (GetByteValue(UNIT_FIELD_BYTES_1, 3) & UNIT_BYTE1_FLAG_FLY_ANIM) || (WireFlags() & (MOVEFLAG_LEVITATING | MOVEFLAG_CAN_FLY)) != 0;
}

bool Creature::IsElite() const
{
    if (IsPet())
    {
        return false;
    }

    uint32 rank = GetCreatureInfo()->Rank;
    return rank != CREATURE_ELITE_NORMAL && rank != CREATURE_ELITE_RARE;
}

bool Creature::IsWorldBoss() const
{
    if (IsPet())
    {
        return false;
    }

    return GetCreatureInfo()->Rank == CREATURE_ELITE_WORLDBOSS;
}

bool Creature::IsRegeneratingHealth()
{
    return GetCreatureInfo()->RegenerateStats & REGEN_FLAG_HEALTH;
}

bool Creature::IsRegeneratingPower()
{
    // The 4.0.x captures show a creature whose power is mana (paladin and mage class) spawning full and regenerating
    // it, whatever its template flags say; a pet has its own rules.
    if (GetPowerType() == POWER_MANA && !IsPet())
    {
        return true;
    }
    return GetCreatureInfo()->RegenerateStats & REGEN_FLAG_POWER;
}
