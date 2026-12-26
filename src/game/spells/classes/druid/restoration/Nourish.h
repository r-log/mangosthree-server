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

#ifndef MANGOSSERVER_SPELLS_CLASSES_DRUID_RESTORATION_NOURISH_H
#define MANGOSSERVER_SPELLS_CLASSES_DRUID_RESTORATION_NOURISH_H

#include "spells/classes/druid/Druid.h"
#include "Utilities/ObjectGuid.h"

class Unit;

/**
 * @file Nourish.h
 * @brief Nourish (50464): the row of Nourish.cpp.
 *
 * Nourish heals 20% more on a target that holds a Rejuvenation, Regrowth, Lifebloom or Wild Growth of its caster. With
 * 60137 (an idol's bonus) it heals that amount's percent more for each of the four the target holds.
 */

namespace Druid
{
    /// How many of Rejuvenation, Regrowth, Lifebloom (either of the two) and Wild Growth cast by `druid` `target` holds.
    uint32 OwnHots(Unit const& target, ObjectGuid druid);

    /// What Nourish's heal is multiplied by for `hots` of those and an idol percent for each of them.
    float NourishMultiplier(uint32 hots, int32 idolPercent);

    /// Registers Nourish's done row on `registry`; answers 1, the rows registered.
    uint32 RegisterNourish(SpellHandlerRegistry& registry);
}

#endif
