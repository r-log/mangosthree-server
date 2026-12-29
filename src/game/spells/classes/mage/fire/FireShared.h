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

#ifndef MANGOSSERVER_SPELLS_CLASSES_MAGE_FIRE_FIRESHARED_H
#define MANGOSSERVER_SPELLS_CLASSES_MAGE_FIRE_FIRESHARED_H

#include "spells/classes/mage/Mage.h"

struct AuraApplyContext;

/**
 * @file FireShared.h
 * @brief What the Fire folder's mechanic files share: Ignite's DoT (Ignite.cpp, Combustion.cpp), Frostfire Bolt's id
 * (FrostfireBolt.cpp, Pyromaniac.cpp), and the leaves that more than one of them call: OrbCostShare (Orb.cpp,
 * MasterOfElements.cpp), PyromaniacTargets and PyromaniacDotApply (Pyromaniac.cpp, FrostfireBolt.cpp), and ShareBase
 * (Ignite.cpp, FrostfireBolt.cpp).
 *
 * The spell ids stand at namespace scope, as they stood in the anonymous namespace of the one file they came from,
 * so the files that share them name them as before; the leaves are in namespace Mage, as the class's other leaves
 * are. Only this folder's files and tests include this header.
 */

/// Ignite's damage over time, the spell the talent's ranks cast.
uint32 const IGNITE_DOT = 12654;

/// Frostfire Bolt.
uint32 const FROSTFIRE_BOLT_SPELL = 44614;

namespace Mage
{
    /// The base mana cost an orb's hit (a row's hitSpell or rankHitSpell) refunds through Master of Elements: the
    /// mage's spell's cost over the hits one orb makes (the due scans of OrbCadenceFor's window, 15); 0 for a spell
    /// that is no orb hit. Defined in Orb.cpp.
    int32 OrbCostShare(uint32 procSpellId, Unit const& mage);

    /// The enemies that hold one or more of `mage`'s holders that make them burn (PyromaniacBurns) and still have time
    /// left: the units whose threat list holds the mage, alive and on his map, each counted once. Defined in
    /// Pyromaniac.cpp.
    uint32 PyromaniacTargets(Unit& mage);

    /// The hit a share of Ignite or Glyph of Frostfire is taken from: `dealt` over `multiplier`, the factors the hit took
    /// that each tick of the share takes again (the victim's damage-taken effects, Spells::DamageTakenMultiplier, and the
    /// caster's bonus at the target's low health, Spells::LowHealthDamageMultiplier), rounded to the nearest; `dealt`
    /// as it is for a multiplier of 0 or below. Defined in Ignite.cpp.
    uint32 ShareBase(uint32 dealt, float multiplier);

    /// The multiplier a share of a hit (Ignite, Glyph of Frostfire) takes its hit back by: the one the hit took
    /// (`takenInHit`), or `now` for an event that carries none (0). Defined in Ignite.cpp.
    float IgniteHitMultiplier(float takenInHit, float now);

    /// 2120, 11366, 12654, 44457, 83853, 88148, 92315: the DoTs Pyromaniac counts, when their holder is added:
    /// the caster's burning enemies are counted again with the new holder on its target (PyromaniacRecount). The call
    /// before the holder is added counts nothing. The holder's boosts still run.
    SpellHandlerOutcome<void> PyromaniacDotApply(AuraApplyContext& ctx);
}

#endif
