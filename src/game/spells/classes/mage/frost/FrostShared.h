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

#ifndef MANGOSSERVER_SPELLS_CLASSES_MAGE_FROST_FROSTSHARED_H
#define MANGOSSERVER_SPELLS_CLASSES_MAGE_FROST_FROSTSHARED_H

#include "spells/classes/mage/Mage.h"

/**
 * @file FrostShared.h
 * @brief What two or more of the Frost folder's mechanic files share: Shatter's ranks (Shatter.cpp, Frostburn.cpp),
 * Frostbolt (Frostbolt.cpp, Frostburn.cpp), Ice Lance (Frostburn.cpp, FingersOfFrost.cpp), Frostfire Bolt and Brain
 * Freeze's buff (FingersOfFrost.cpp, BrainFreeze.cpp), Ice Barrier (IceBarrier.cpp, ReactiveBarrier.cpp), and the
 * leaves that more than one of the files call: EffectValue, which Frostburn.cpp defines and IceBarrier.cpp,
 * ImprovedFreeze.cpp and PiercingChill.cpp call too; CastTimeGoingOff, which Shatter.cpp defines and Frostburn.cpp
 * calls too; PiercingChillTalent and PiercingChillCount (PiercingChill.cpp, Frostbolt.cpp); CountsAsFrozen and
 * FrozenKind (Shatter.cpp, Frostburn.cpp); UsesFingers (FingersOfFrost.cpp, Frostburn.cpp, Shatter.cpp);
 * UsesBrainFreeze (BrainFreeze.cpp, FingersOfFrost.cpp); GiveFingers (FingersOfFrost.cpp, ImprovedFreeze.cpp); and
 * IceLanceMultiplier (FingersOfFrost.cpp, Frostburn.cpp).
 *
 * The spell ids stand at namespace scope, as they stood in the anonymous namespace of the one file they came from,
 * so the files that share them name them as before; the leaves are in namespace Mage, as the class's other leaves
 * are. Only this folder's files and tests include this header.
 */

uint32 const SHATTER_RANK_ONE = 11170;
uint32 const SHATTER_RANK_TWO = 12982;
uint32 const FROSTBOLT = 116;
uint32 const ICE_LANCE_SPELL = 30455;
uint32 const FROSTFIRE_BOLT = 44614;
uint32 const BRAIN_FREEZE_BUFF = 57761;
uint32 const ICE_BARRIER = 11426;

namespace Mage
{
    /// How a mage's spell counts its target for the frozen rules.
    enum FrozenKind
    {
        NOT_FROZEN,                                 ///< the spell takes none of the frozen bonuses
        REALLY_FROZEN,                              ///< the target holds the frozen aura state
        FINGERS                                     ///< the target does not, and the spell counts it as frozen all the same
    };

    /// How `spell`, cast by `caster` at `target` with the cast time `castTime` its timer started at, counts the target
    /// for damage of `damageType`: REALLY_FROZEN when the target holds the frozen aura state; else, for a hit, FINGERS
    /// for a spell that uses a Fingers of Frost charge (UsesFingers); else NOT_FROZEN, and always NOT_FROZEN for a
    /// periodic effect (DOT) at a target that is not frozen. Deep Freeze's damage (71757) counts the target by its
    /// own state alone. Defined in Shatter.cpp.
    FrozenKind CountsAsFrozen(Unit const& caster, Unit const& target, SpellEntry const& spell,
                              DamageEffectType damageType, uint32 castTime);

    /// Whether `spell`, cast by `caster` with the cast time `castTime` its timer started at, uses a Fingers of Frost
    /// charge: the caster holds Fingers of Frost (44544) and the spell is Ice Lance (30455), Deep Freeze (44572), or a
    /// Frostfire Bolt (44614) that uses Brain Freeze's buff (UsesBrainFreeze: it went off as it started while he held
    /// the buff). A bolt cast in full uses no charge, under a buff that came during the cast too. The target's state
    /// plays no part. Defined in FingersOfFrost.cpp.
    bool UsesFingers(Unit const& caster, SpellEntry const& spell, uint32 castTime);

    /// Whether `spell`, cast by `caster` with the cast time `castTime` its timer started at, uses Brain Freeze's buff
    /// (57761): a Fireball (133) or a Frostfire Bolt (44614) that went off as it started (`castTime` 0) while the
    /// caster holds the buff, so the buff made it instant. A cast that took its time keeps the buff, one that came
    /// during the cast too. Defined in BrainFreeze.cpp.
    bool UsesBrainFreeze(Unit const& caster, SpellEntry const& spell, uint32 castTime);

    /// Gives `mage` `charges` charges of Fingers of Frost: one triggered cast of the buff (44544) at himself per
    /// charge, each a stack, up to the buff's two. Defined in FingersOfFrost.cpp.
    void GiveFingers(Unit& mage, uint32 charges);

    /// Ice Lance's done multiplier: its effect-1 percent `doubledPercent` (100: double damage) at a target it counts as
    /// frozen, times `fingersPercent` more when it uses a Fingers of Frost charge; 1 for neither. Defined in
    /// FingersOfFrost.cpp.
    float IceLanceMultiplier(bool countsAsFrozen, bool fingersUp, int32 doubledPercent, int32 fingersPercent);

    /// How many units the chill of a Frostbolt crit chills, for a mage who knows `talentSpell` (Piercing Chill, 83156
    /// or 83157): the Frostbolt's target among them, or, when the crit killed it, that many others nearest where it
    /// lies. That spell's effect 0 value in the spell store (1 or 2); 0 for any other spell, or when the store lacks
    /// it. Defined in PiercingChill.cpp.
    int32 PiercingChillCount(uint32 talentSpell);

    /// The value of effect `index` of spell `spellId` in the spell store; 0 when the store lacks the spell.
    int32 EffectValue(uint32 spellId, SpellEffectIndex index);

    /// The cast time in ms that the caster's cast of `spell` in one of his current spell slots started with, when that
    /// cast has not been launched yet: the cast whose hit the crit-chance and damage-done hooks reckon as it goes off.
    /// 0 when it is not above 0, and when no slot holds such a cast, as for a triggered cast, which stands in none.
    uint32 CastTimeGoingOff(Unit const& caster, SpellEntry const& spell);

    /// The rank of Piercing Chill `mage` knows: 83157, else 83156; 0 when he knows neither.
    uint32 PiercingChillTalent(Unit const& mage);
}

#endif
