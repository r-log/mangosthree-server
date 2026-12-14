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

#ifndef MANGOSSERVER_SPELLS_CLASSES_WARRIOR_STRIKESOFOPPORTUNITY_H
#define MANGOSSERVER_SPELLS_CLASSES_WARRIOR_STRIKESOFOPPORTUNITY_H

#include "spells/classes/warrior/Warrior.h"

/**
 * @file StrikesOfOpportunity.h
 * @brief Strikes of Opportunity, the Arms mastery: the leaves of StrikesOfOpportunity.cpp.
 *
 * The 4.3.4 client's text of the mastery (76838) reads "Grants a chance for your melee attacks to instantly trigger an
 * additional melee attack for 100% normal damage. Each point of Mastery increases this chance by 2.2%": the chance is
 * the first effect's bonus coefficient (2.2) times the warrior's mastery points, to the hundredth (the aura's own
 * amount holds the whole percent, which nothing reads). StrikesOfOpportunity.cpp registers two rows of 76838: a
 * check-proc row that lets every melee event of the warrior reach the proc but Heroic Throw's, Execute's, Slam's (1464)
 * and its hit's (50782) and Opportunity Strike's own (the retail 4.3.4 sniff, build 15595, 2012-05-28: Heroic Throw 0
 * of 17, Execute 1 of 19, Slam 1 of 12) and every off-hand cast (an off-hand white swing rolls, as it did), and the
 * on-proc row of the first effect: a cast rolls once, at its first hit (a Cleave or a Whirlwind that hits several units
 * rolls one chance), and a roll that lands casts Opportunity Strike (76858, 100 percent normalized weapon damage) at
 * the unit hit.
 */

namespace Warrior
{
    /// Registers the mastery's two rows on `registry`; answers 2, the rows registered.
    uint32 RegisterStrikesOfOpportunity(SpellHandlerRegistry& registry);

    /// Strikes of Opportunity, the mastery's aura.
    uint32 const STRIKES_OF_OPPORTUNITY = 76838;

    /// The extra strike a proc casts.
    uint32 const OPPORTUNITY_STRIKE = 76858;

    /// Whether an event of `spellId` (0 for a white swing) may start the mastery: every spell but Heroic Throw,
    /// Execute, Slam and its hit and Opportunity Strike, and no off-hand cast (`offHand` with a spell: Bladestorm's
    /// 95738 and Whirlwind's 44949 among them), so that a tick or a Whirlwind of two weapons rolls once; an off-hand
    /// white swing (spell 0) rolls.
    bool StrikesOfOpportunityProcsFrom(uint32 spellId, bool offHand);

    /// The chance, in percent, of one cast or swing: the effect's bonus coefficient times the mastery points, unrounded
    /// (a coefficient of 2.2 and 10.3 points is 22.66, not 22); 0 below zero points.
    float StrikesOfOpportunityChance(float coefficient, float masteryPoints);
}

#endif
