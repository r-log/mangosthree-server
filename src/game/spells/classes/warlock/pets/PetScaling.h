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

#ifndef MANGOSSERVER_SPELLS_CLASSES_WARLOCK_PETSCALING_H
#define MANGOSSERVER_SPELLS_CLASSES_WARLOCK_PETSCALING_H

#include "spells/classes/warlock/Warlock.h"

/**
 * @file PetScaling.h
 * @brief The six scaling passives of the warlock's demons (Warlock Pet Scaling 01 to 06 in the client's data), and
 * Glyph of Voidwalker: the leaves of PetScaling.cpp.
 *
 * Every demon of the five families learns the six passives (Spells::PetScalingPassive), whose auras carry no amount in
 * the client's data: the retail 4.3.4 sniff (build 15595, 2012-05-28) shows all six on each of the 25 demon units it
 * holds, cast by the demon itself, with the amounts of their effects carried by the aura updates. PetScaling.cpp
 * registers three AuraAmount rows, which write the amounts at the passive's cast and again whenever the demon follows
 * its owner (Pet::UpdateOwnerScaling):
 *  - 34947: effect 0 (maximum health) the demon's share of its owner's maximum health on top of its base health,
 *    effect 1 (attack power) his spell power, effect 2 (spell damage, all magic schools) half of it;
 *  - 34956: effect 0 (maximum mana) the demon's share of his maximum mana;
 *  - 89953: effect 0 (crit chance) his spell crit as a whole percent, effect 2 (spell penetration, all magic schools)
 *    his spell penetration. Effect 1 (haste) stays 0: the demon's cast haste and swing time take his haste exactly,
 *    which an integer aura cannot carry, in Pet::UpdateOwnerScaling.
 * The other effects (armor and resistances, mana regeneration, hit and expertise) keep their 0. The rows act for the
 * five demons (creature entries 416, 417, 1860, 1863 and 17252) of a warlock player alone: the Infernal and the
 * Doomguard, whose skill line lists the passives too, keep their 0.
 * A warlock's "spell power" is the higher of his fire and shadow spell power (UnitCombat::SpellBaseDamageBonusDone).
 */

namespace Warlock
{
    /// Registers the three AuraAmount rows of the scaling passives on `registry`: 34947, 34956 and 89953; answers 3,
    /// the rows registered.
    uint32 RegisterPetScaling(SpellHandlerRegistry& registry);

    /// The share of its owner's maximum health that the demon of creature entry `entry` takes, on top of its base
    /// health: the Felhunter's (417) 0.6916 and the Imp's (416) 0.6450 from the retail 4.3.4 sniff (build 15595,
    /// 2012-05-28), where a Felhunter's maximum health fits its base plus 0.6916 of its owner's over six pairs of an
    /// owner and a Felhunter and the one pair of an owner and an Imp gives 0.6450; the Voidwalker (1860), Succubus
    /// (1863) and Felguard (17252) take the Felhunter's, for the sniff holds no pair of theirs; 0 for any other
    /// creature.
    double DemonHealthShare(uint32 entry);

    /// The share of its owner's maximum mana that the demon of creature entry `entry` takes, on top of its base mana,
    /// from the retail 4.3.4 sniff (build 15595): the Felhunter's and the Succubus' 0.5316455 (13 pairs fit "base +
    /// int(0.5316455 x his)"), the Imp's 0.6584, the Voidwalker's and the Felguard's 0.5655 (no pair of theirs); 0 for
    /// any other creature.
    double DemonManaShare(uint32 entry);

    /// The amount of the maximum health effect of Scaling 01 for the demon of creature entry `entry`, whose base health
    /// is `createHealth`, of an owner whose maximum health is `ownerMaxHealth`: the share of his health, cut to a whole
    /// number. For the Voidwalker (1860) of an owner whose Glyph of Voidwalker adds `glyphPercent` percent (its effect
    /// 0, 20), the whole health, base and share, is raised by that percent first and the base taken off again, so the
    /// demon's maximum health is the raised total. `glyphPercent` counts for the Voidwalker alone.
    int32 DemonHealthAmount(uint32 entry, uint32 createHealth, uint32 ownerMaxHealth, int32 glyphPercent);

    /// The amount of the maximum mana effect of Scaling 02 for the demon of creature entry `entry` of an owner whose
    /// maximum mana is `ownerMaxMana`: the share of his mana, cut to a whole number.
    int32 DemonManaAmount(uint32 entry, uint32 ownerMaxMana);

    /// The amount of the attack power effect of Scaling 01 for an owner whose spell power is `spellPower`: all of it
    /// (the 4.x Felguard tooltips write "($SP*0.5)*2" into their attack power terms); 0 for a spell power below 0.
    int32 DemonAttackPower(int32 spellPower);

    /// The amount of the spell damage effect of Scaling 01 for an owner whose spell power is `spellPower`: half of it
    /// ("$SP*0.5" in the 4.x demon spell tooltips), cut to a whole number; 0 for a spell power below 0.
    int32 DemonSpellDamage(int32 spellPower);

    /// The amount of the crit effect of Scaling 06 for an owner whose fire spell crit is `fireCrit` percent and shadow
    /// spell crit `shadowCrit`: the higher, cut to a whole percent (the aura carries whole numbers).
    int32 DemonSpellCrit(float fireCrit, float shadowCrit);
}

#endif
