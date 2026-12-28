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

#ifndef MANGOSSERVER_COMBAT_PETOWNERSHARE_H
#define MANGOSSERVER_COMBAT_PETOWNERSHARE_H

#include "Platform/Define.h"

class Unit;

/**
 * @file PetOwnerShare.h
 * @brief The pets whose maximum health and mana are a share of their master's.
 *
 * The Water Elemental's maximum health is its level's base plus a share of its master's maximum health, and its mana
 * the level's base plus a share of his maximum mana (retail 4.3.4 sniff, build 15595: thirteen health pairs fit
 * 3946 + int(0.531632 x owner maximum health) and five mana pairs 6400 + int(0.5 x owner maximum mana), at three
 * owners). The shares are held as double: a float holds 0.531632 to the same results on those pairs, but not the
 * demons' 0.5316455, whose fit needs the seventh digit.
 *
 * The death knight's ghoul takes its numbers from its owner through its scaling passives, and a point of its stamina
 * gives it 14 health at level 85, the same as a player (the same sniff: 65447 - 14921 = 14 x 3609). So does a point
 * of a hunter pet's, and a hunter's pet keeps its health percentage as its maximum changes (93865 of 101625 became
 * 85763 of 92847).
 */

namespace Combat
{
    /// A pet's shares of its master's maximum health and maximum mana.
    struct PetOwnerShare
    {
        double health;
        double mana;
    };

    /// The shares of the pet whose creature entry is `creatureEntry` (510, the Water Elemental), or null for any other.
    PetOwnerShare const* PetOwnerShareOf(uint32 creatureEntry);

    /// A pet's maximum from its owner's: `base` plus `share` of `ownerMaximum`, the share truncated to whole points.
    uint32 PetMaxFromOwner(uint32 base, uint32 ownerMaximum, double share);

    /// Whether a pet of this creature takes its numbers from its owner through its scaling passives: the ghoul 26125.
    bool PetFollowsOwnerByPassives(uint32 creatureEntry);

    /// The health one point of its stamina gives a pet of this creature: the ghoul and a hunter's pet 14, any other 10.
    float PetHealthPerStamina(uint32 creatureEntry, bool huntersPet = false);

    /// The health a living hunter's pet holds as its maximum goes from `oldMax` (not 0) to `newMax`: the same share of
    /// it, never below 1, and all of it for a full pet.
    uint32 PetHealthKept(uint32 health, uint32 oldMax, uint32 newMax);

    /// The factor `unit`'s melee haste puts on a swing time (below 1 for haste): the swing its field holds over the
    /// swing without haste (Unit::GetAttackTime divides the haste out again); 1 for a unit with no swing time.
    float MeleeHasteFactor(Unit const& unit);

    /// The haste `pet` holds from auras that speed its swing and that `owner` holds from the same spell in his cast
    /// haste, as a factor above 1 (1 when there is none): Bloodlust on both is in the owner's cast haste already, so a
    /// pet whose swing takes that haste multiplies this in, and its own aura speeds it once. Defined beside its caller,
    /// Pet::UpdateOwnerScaling, in StatSystem.cpp, which reads auras.
    float HasteHeldByBoth(Unit const& pet, Unit const& owner);

    /// The factor on the plain swing time of `summon`, a guardian that follows `owner`'s melee haste: the owner's
    /// (MeleeHasteFactor) without the auras the summon's own speed its swing with (the same spell, or another of its raid
    /// group), and without Bloodlust, Heroism, Time Warp and Ancient Hysteria, which are buffs on the summon itself. A
    /// summon that holds such a buff is sped by its own aura once; one made after it was cast gets none of it. Defined
    /// beside HasteHeldByBoth, in StatSystem.cpp.
    float SummonHasteFactor(Unit const& summon, Unit const& owner);
}

#endif
