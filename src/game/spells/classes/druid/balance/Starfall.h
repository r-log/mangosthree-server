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

#ifndef MANGOSSERVER_SPELLS_CLASSES_DRUID_BALANCE_STARFALL_H
#define MANGOSSERVER_SPELLS_CLASSES_DRUID_BALANCE_STARFALL_H

#include "data/dbc/DBCEnums.h"
#include "data/dbc/SharedDefines.h"
#include "spells/classes/druid/Druid.h"

struct AuraApplyContext;

/**
 * @file Starfall.h
 * @brief Starfall: the enemies a wave of stars may fall on, and the forms that end it.
 *
 * Starfall (48505) casts 50286 every second; 50286 takes the enemies around the druid and casts the star (50288) at
 * two of them. The stars fall only on enemies that fight him or his group: none on a critter, on an enemy in stealth,
 * or on one held by a confusion, a stun, a fear or a Hex that damage breaks. Shifting into an animal form ends the
 * spell; mounting ends it by its own interrupt flag.
 */

namespace Druid
{
    /// Starfall, the aura on the druid; its wave, which takes the enemies; the star a wave casts at each.
    uint32 const STARFALL = 48505;
    uint32 const STARFALL_WAVE = 50286;
    uint32 const STARFALL_STAR = 50288;

    /// What is asked of an enemy a wave of Starfall reaches.
    struct StarfallTarget
    {
        bool fightsUs;      ///< a creature that has him or his group on its threat list, or a player in combat
        bool critter;       ///< a critter
        bool stealthed;     ///< it has a stealth aura
        bool held;          ///< a confusion, a stun, a fear or a Hex that damage breaks holds it
    };

    /// A star may fall on the enemy: it fights him or his group and is none of a critter, stealthed or held.
    bool StarfallMayHit(StarfallTarget const& target);

    /// Cat, Bear, Travel, Aquatic, Flight and Swift Flight Form end Starfall; Moonkin and Tree of Life do not.
    bool EndsStarfall(ShapeshiftForm form);

    /// FormWatcher::entered: an animal form takes Starfall off.
    void StarfallOnShift(AuraApplyContext& ctx, ShapeshiftForm form);

    /// The SelectTargets and DummyEffect rows of 50286; answers 2.
    uint32 RegisterStarfall(SpellHandlerRegistry& registry);
}

#endif
