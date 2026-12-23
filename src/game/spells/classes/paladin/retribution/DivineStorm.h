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

#ifndef MANGOSSERVER_SPELLS_CLASSES_PALADIN_RETRIBUTION_DIVINESTORM_H
#define MANGOSSERVER_SPELLS_CLASSES_PALADIN_RETRIBUTION_DIVINESTORM_H

#include "spells/classes/paladin/Paladin.h"

/**
 * @file DivineStorm.h
 * @brief Divine Storm (53385, Retribution) and its heal (54171, 54172): the leaves of DivineStorm.cpp.
 *
 * The client's text reads "An instant attack that causes 100% weapon damage to all enemies within 8 yards. The Divine
 * Storm heals up to 3 party or raid members totaling 25% of the damage caused, and will grant a charge of Holy Power
 * if it hits 4 or more targets." Its first effect energizes the caster by 1 Holy Power on every cast, which the text
 * does not say: DivineStorm.cpp takes that effect off the caster's own hit (a pre-hit row) and gives the charge at the
 * cast's end when the cast landed on 4 or more enemies (an after-cast row, through UnitCombat::EnergizeBySpell).
 *
 * Its second effect, a dummy, holds the heal's 25 percent and carries no heal: the after-hit row casts the heal's
 * trigger (54171) at the caster for each enemy the hit damaged, with that enemy's share of the heal as its base
 * points (the damage dealt and the part an absorb took, times the 25 percent). The trigger's one effect is a dummy
 * aimed at the raid around the caster: a target-selection row keeps the 3 most injured members of the caster's raid or
 * party (the pets and the caster included, as Circle of Healing's pick) and keeps their count as the cast's word; the
 * dummy-effect row casts the heal itself (54172) at each of them with that share divided by the count. Each damaged
 * enemy therefore sends one heal to each of up to 3 members, and the heals of the whole cast total 25 percent of its
 * damage.
 *
 * Divine Storm is one of the seven attacks Divine Purpose names: the cast's end rolls the talent once for a cast that
 * landed on an enemy (Paladin::RollDivinePurpose), after the charge of Holy Power.
 */

namespace Paladin
{
    /// Registers Divine Storm's rows on `registry`: the pre-hit, after-hit and after-cast rows of 53385, and the
    /// target-selection and dummy-effect rows of its heal trigger 54171; answers 5, the rows registered.
    uint32 RegisterDivineStorm(SpellHandlerRegistry& registry);

    /// Whether a Divine Storm that landed on `enemiesHit` enemies gives its charge of Holy Power: on 4 or more (the
    /// text's "4 or more targets"), not on fewer.
    bool DivineStormGivesHolyPower(uint32 enemiesHit);

    /// The heal one enemy's hit sends: `percent` percent of the damage the hit dealt and the part an absorb took,
    /// whole numbers cut as the engine cuts them. 0 for a hit that dealt and lost nothing and for a percent of 0 or
    /// less; a sum beyond the largest base points is held to it.
    int32 DivineStormHeal(uint32 damage, uint32 absorbed, int32 percent);

    /// The part of `heal` each of `members` receives (a count below 1 counts 1), whole numbers cut as the engine cuts
    /// them: the parts of a heal that does not divide by the count come to less than it by up to the count less one. 0
    /// for a heal of 0 or less.
    int32 DivineStormShare(int32 heal, int32 members);
}

#endif
