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

#ifndef MANGOSSERVER_SPELLS_CLASSES_PALADIN_HOLY_ILLUMINATEDHEALING_H
#define MANGOSSERVER_SPELLS_CLASSES_PALADIN_HOLY_ILLUMINATEDHEALING_H

#include "spells/classes/paladin/Paladin.h"

/**
 * @file IlluminatedHealing.h
 * @brief Illuminated Healing (76669, the Holy mastery): the leaves of IlluminatedHealing.cpp.
 *
 * IlluminatedHealing.cpp registers an on-proc row on 76669 and an after-hit row on Holy Radiance's pulse 86452. Each
 * heal of the paladin's leaves an absorb (86273) on the unit it healed, as large as the mastery's percent of the whole
 * heal: the heal after its crit and the target's healing modifiers, before the target's heal absorbs and before
 * overheal. The percent is the mastery effect's coefficient times the paladin's mastery points, exact (1.5 a point:
 * 12 percent at the 8 points the passive gives, 14.04 percent in the retail 4.3.4 sniff's packets 41460 and 98832).
 * A new heal adds to the shield the paladin's earlier heals left and starts its 15 seconds again, and the shield
 * never holds more than a third of the paladin's maximum health. Another paladin's shield on the same unit stands
 * beside his (Spells::StandsPerCaster). The pulses of Holy Radiance start no proc of their own, so the after-hit row
 * stands in for the proc on them.
 *
 * The mastery shields every direct heal of the paladin's, on himself too, except the five heals his talents cast on him
 * (Protector of the Innocent's 94286, 94288 and 94289, Enlightened Judgements' 87188 and 87189; retail 4.3.4 sniff: none
 * of 30 left an absorb). The client's data gives the mastery's aura the bit that lets it proc from the casts an aura
 * triggers (AttributesEx3 0x04000000), and ProcTables.cpp lets the five heals start such procs, so a check-proc row on
 * 76669 refuses them.
 */

namespace Paladin
{
    /// Registers the on-proc and check-proc rows of Illuminated Healing (76669) and the after-hit row of Holy Radiance's
    /// pulse (86452) on `registry`; answers 3, the rows registered.
    uint32 RegisterIlluminatedHealing(SpellHandlerRegistry& registry);

    /// Whether `spellId` is one of the five heals the paladin's talents cast on himself: Protector of the Innocent's
    /// (94286, 94288, 94289) and Enlightened Judgements' (87188, 87189). The mastery's check-proc row refuses them.
    bool IsTalentSelfHeal(uint32 spellId);

    /// The absorb a heal leaves: `masteryPercent` percent of `wholeHeal`, rounded to the nearest point. 0 when either
    /// is 0 or less.
    int32 IlluminatedShield(float masteryPercent, uint32 wholeHeal);

    /// What the shield holds after a heal: the points `left` of it and `added`, at most a third of the paladin's
    /// maximum health `casterMaxHealth` (rounded down). A shield left over that third is brought down to it.
    int32 IlluminatedShieldKept(int32 left, int32 added, uint32 casterMaxHealth);
}

#endif
