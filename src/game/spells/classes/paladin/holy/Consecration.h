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

#ifndef MANGOSSERVER_SPELLS_CLASSES_PALADIN_HOLY_CONSECRATION_H
#define MANGOSSERVER_SPELLS_CLASSES_PALADIN_HOLY_CONSECRATION_H

#include "spells/classes/paladin/Paladin.h"

class ObjectGuid;

/**
 * @file Consecration.h
 * @brief Consecration (26573, Holy): the leaf of Consecration.cpp.
 *
 * The cast (10 s, 12 s with Glyph of Consecration) puts a dummy aura on the paladin whose effect 1 ticks every second,
 * and its third effect casts 82366, which summons the ground (creature 43499, summon properties 3002: a temporary
 * summon of the paladin's, with no owner link a unit keeps). The client's text reads "Consecrates the land beneath the
 * Paladin, doing ${81297m1 x 10} Holy damage over 10 sec to enemies who enter the area": the damage is the tick 81297,
 * which strikes the enemies within 8 yards of a point. Each tick of the aura casts 81297 at the point of the paladin's
 * ground, triggered, as the paladin's own cast (PeriodicTickContext::CastTriggeredAt); the tick's own coefficients give
 * its spell power and attack power shares. A paladin whose ground is not found (the summon failed, the creature is
 * gone) deals nothing: the tick finds no point.
 *
 * The aura's second effect names the caster (its first target type) and the enemies within 8 yards of the cast (its
 * second, which for an aura fills every enemy around the cast's destination into the list the first left), so the
 * engine would put a holder of 26573 on each of them too, with its debuff and the combat it starts, and each of those
 * holders would cast the tick again every second. Retail's cast lists the paladin as its only target (the retail
 * 4.3.4 sniff, build 15595, packets 34542, 67136 and 103805). A target-selection row on effect 1 takes every unit but
 * the caster out of the list, so no such holder lands; the tick row also ends the tick of a holder on any other unit,
 * as a second line of defence. Effect 2, the trigger of the summon, has a list of its own and is not touched.
 */

namespace Paladin
{
    /// Registers Consecration's target-selection and periodic-tick rows (both on 26573, effect 1) on `registry`;
    /// answers 2, the rows registered.
    uint32 RegisterConsecration(SpellHandlerRegistry& registry);

    /// Whether a creature of `entry`, `alive` or not, summoned by `summoner`, is the ground of the paladin `paladin`:
    /// the ground's creature (43499), standing, and made by him.
    bool IsConsecrationGround(uint32 entry, bool alive, ObjectGuid const& summoner, ObjectGuid const& paladin);

    /// Whether a holder of Consecration on the unit `holderUnit` is the paladin `caster`'s own, the one whose tick
    /// casts the damage: the holder stands on the paladin himself. False for a holder on an enemy the area aura
    /// reached, and for two units with no guid.
    bool IsConsecrationOwnHolder(ObjectGuid const& holderUnit, ObjectGuid const& caster);
}

#endif
