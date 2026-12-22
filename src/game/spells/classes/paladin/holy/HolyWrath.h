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

#ifndef MANGOSSERVER_SPELLS_CLASSES_PALADIN_HOLY_HOLYWRATH_H
#define MANGOSSERVER_SPELLS_CLASSES_PALADIN_HOLY_HOLYWRATH_H

#include "spells/classes/paladin/Paladin.h"

/**
 * @file HolyWrath.h
 * @brief Holy Wrath (2812, Holy) and its glyph (56420): the leaves of HolyWrath.cpp.
 *
 * The client's text reads "Sends bolts of holy power in all directions, causing ${0.61 x $SPH + m1} Holy damage
 * divided among all targets within 10 yds and stunning all Demons, Dragonkin, Elementals (with the glyph) and Undead
 * for 3 sec." Both effects (the damage and the stun) take the same ten yards around the caster, so the engine fills
 * one target list for them. HolyWrath.cpp counts the list's units in a target-selection row on the damage effect and
 * keeps the count as the cast's word; the effect-value row on the damage effect then makes each unit's damage the
 * whole (the base and 0.61 of the caster's Holy spell power) divided by that count. A pre-hit row takes the stun off
 * every unit that is not of a type the text names.
 *
 * The count leaves critters out (patch 4.0.6: "critters no longer count in the split"): the damage of the units that
 * are not critters is divided by the units that count. An after-cast row rolls Divine Purpose, once for a cast that
 * struck an enemy (Paladin::RollDivinePurpose).
 */

namespace Paladin
{
    /// Registers Holy Wrath's target-selection (effect 0), effect-value (effect 0), pre-hit and after-cast rows (all on
    /// 2812) on `registry`; answers 4, the rows registered.
    uint32 RegisterHolyWrath(SpellHandlerRegistry& registry);

    /// Whether a unit of the creature type `creatureType` (CREATURE_TYPE_*) counts in the number the damage is divided
    /// by: every type but a Critter. A unit of the count that is dead or out of the caster's sight is left out as
    /// well; that part is the target-selection row's, which reads the unit.
    bool HolyWrathCountsType(uint32 creatureType);

    /// The damage each of `targets` units takes: `value` plus 0.61 of `spellPower` (below 0 it counts 0), the sum
    /// divided by `targets` (a count below 1 counts 1), whole numbers cut as the engine cuts them.
    int32 HolyWrathShare(int32 value, int32 spellPower, uint32 targets);

    /// Whether Holy Wrath stuns a unit of the creature type `creatureType` (CREATURE_TYPE_*): a Demon or an Undead, and
    /// with Glyph of Holy Wrath (`glyph`) a Dragonkin or an Elemental too.
    bool HolyWrathStuns(uint32 creatureType, bool glyph);
}

#endif
