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

#ifndef MANGOSSERVER_SPELLS_CLASSES_HUNTER_PETSCALING_H
#define MANGOSSERVER_SPELLS_CLASSES_HUNTER_PETSCALING_H

#include "spells/classes/hunter/Hunter.h"

class Unit;

/**
 * @file PetScaling.h
 * @brief The scaling passives of a hunter's pet (Hunter Pet Scaling 01, 02, 03 and 05 in the client's data): the leaves
 * of PetScaling.cpp.
 *
 * A hunter player's pet learns the five passives (Spells::PetScalingPassive), whose auras carry no amount in the
 * client's data. PetScaling.cpp registers four AuraAmount rows, which write the amounts at the passive's cast and again
 * whenever the pet follows its owner (Pet::UpdateOwnerScaling):
 *  - 34902: effect 0 (maximum health) a share of his maximum health by the pet's type and level, effect 1
 *    (attack power) 0.425 of his ranged attack power, effect 2 (spell damage, all magic schools) 0.125 of it;
 *  - 34903: fire, frost and nature resistance, each 40% of his;
 *  - 34904: shadow and arcane resistance, each 40% of his, and armor, 70% of his;
 *  - 89446: effect 0 (crit chance) his ranged crit as a whole percent, effect 2 (spell penetration, all magic schools)
 *    his spell penetration. Effect 1 (haste) stays 0: an integer aura cannot carry it, the pet's cast haste and swing
 *    time take his haste in Pet::UpdateOwnerScaling.
 * 61017 (Scaling 04: hit, spell hit, expertise) keeps its 0 and holds no row: a pet's rolls already take its owner's
 * hit (Combat::HitInheritance), and an amount here would count it twice.
 *
 * The health share: the retail 4.3.4 sniff (build 15595) fits a level 85 Ferocity pet's maximum health to 6448 +
 * 0.66987 of its owner's. Every family's passive raises maximum health by 5%, which the server puts over base and share
 * alike, so the share the aura carries is 0.66987 / 1.05 = 0.637971 (and the base, a database row, 6448 / 1.05 =
 * 6141). The same sniff's pets fit that share x (level - 1) / 84 below level 85, x 13/12 for a Cunning pet and x 14/12
 * for a Tenacity one. The type is the marker passive the family learns (87887, 87884, 87891), not the talent type of
 * CreatureFamily: foxes are Ferocity there and learn the Cunning marker.
 */

namespace Hunter
{
    /// The hunter player who owns `pet`, a pet object; NULL for any other unit or owner.
    Unit* OwningHunter(Unit& pet);

    /// The marker passive (87887, 87884 or 87891) among the passives of the creature family `family`; 0 for none,
    /// which counts as Ferocity.
    uint32 PetTypeMarker(uint32 family);

    /// The share of the owner's maximum health for a pet of level `level` whose family learns `typeMarker`: 0.637971
    /// x (level - 1) / 84, x 13/12 Cunning, x 14/12 Tenacity, cut to a whole number (the family passive's 5% is not in
    /// it).
    int32 PetHealthShare(uint32 ownerMaxHealth, uint32 typeMarker, uint32 level);

    /// 0.425 of the owner's ranged attack power, cut to a whole number; 0 for a negative one.
    int32 PetAttackPowerShare(float rangedPower);

    /// 0.125 of the owner's ranged attack power, cut to a whole number; 0 for a negative one.
    int32 PetSpellDamageShare(float rangedPower);

    /// 70% of the owner's armor, cut to a whole number.
    int32 PetArmorShare(uint32 armor);

    /// 40% of one of the owner's resistances, cut to a whole number.
    int32 PetResistanceShare(uint32 resistance);

    /// The owner's ranged crit chance as a whole percent, truncated.
    int32 PetCrit(float rangedCritPercent);

    /// Registers the four AuraAmount rows of the scaling passives on `registry`: 34902, 34903, 34904 and 89446; answers
    /// 4, the rows registered.
    uint32 RegisterPetScaling(SpellHandlerRegistry& registry);
}

#endif
