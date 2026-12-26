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

#ifndef MANGOSSERVER_SPELLS_CLASSES_PALADIN_RETRIBUTION_HANDOFLIGHT_H
#define MANGOSSERVER_SPELLS_CLASSES_PALADIN_RETRIBUTION_HANDOFLIGHT_H

#include "spells/classes/paladin/Paladin.h"

/**
 * @file HandOfLight.h
 * @brief Hand of Light (76672, the Retribution mastery): the leaves of HandOfLight.cpp.
 *
 * HandOfLight.cpp registers a check-proc row and an on-proc row on 76672. The mastery's text reads "Your Templar's
 * Verdict, Crusader Strike, and Divine Storm abilities deal a percentage of their normal damage as additional Holy
 * damage": the check-proc row keeps the hits of those three spells that dealt damage or were absorbed, and the on-proc
 * row casts 96172 at the victim for the mastery's percent of the whole hit, its absorbed part included. The percent is
 * the mastery effect's coefficient times the paladin's mastery points, exact (2.1 a point, 16.8 percent at the 8 points
 * the passive gives); Inquisition's 30 percent more Holy damage multiplies it. 96172 has its Holy damage as its first
 * effect's base points, takes no damage modifier at all (it is melee-class: UnitCombat::MeleeDamageBonusDone returns
 * its amount at once for its attribute, before even the spell modifiers). It is never dodged or parried
 * (Spells::RollsNoAvoidance), and it takes neither the target's damage-taken percents nor resilience again, nor is it
 * blocked (Spells::ShareTakesNoTakenStep): it is the same part of its parent on every target.
 */

namespace Paladin
{
    /// Registers Hand of Light's check-proc row and on-proc row (76672) on `registry`; answers 2, the rows registered.
    uint32 RegisterHandOfLight(SpellHandlerRegistry& registry);

    /// Whether an event is a hit Hand of Light follows: the hit of `spellId` is Templar's Verdict (85256), Crusader
    /// Strike (35395) or Divine Storm (53385) and `damage` or `absorbed` is above 0 (a hit that dealt damage, or one an
    /// absorb took whole). A swing (spell 0), another spell, and a hit that dealt and lost nothing are none.
    bool HandOfLightFollows(uint32 spellId, uint32 damage, uint32 absorbed);

    /// The base points of Hand of Light's hit: `masteryPercent` percent of `hit` (the parent's damage and its absorbed
    /// part), times `holyMultiplier` (the paladin's Holy-only damage percents, 1.30 under Inquisition), rounded to the
    /// nearest point. 0 for a hit or a percent of 0 or less.
    int32 HandOfLightDamage(float masteryPercent, uint32 hit, float holyMultiplier);
}

#endif
