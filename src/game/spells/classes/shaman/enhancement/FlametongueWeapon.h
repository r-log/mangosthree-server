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

#ifndef MANGOSSERVER_SPELLS_CLASSES_SHAMAN_ENHANCEMENT_FLAMETONGUEWEAPON_H
#define MANGOSSERVER_SPELLS_CLASSES_SHAMAN_ENHANCEMENT_FLAMETONGUEWEAPON_H

#include "spells/classes/shaman/Shaman.h"
#include "data/dbc/DBCEnums.h"
#include "data/dbc/SharedDefines.h"

class Unit;

/**
 * @file FlametongueWeapon.h
 * @brief Flametongue Weapon (8024, equip spell 10400): the fire damage of each hit of the imbued weapon: the leaves of
 * FlametongueWeapon.cpp.
 *
 * FlametongueWeapon.cpp registers an on-proc row on 10400 effect 0. The 4.3.4 client's text of 8024 reads "each hit
 * causes $/77;s2 to $/25;s2 additional Fire damage, based on the speed of the weapon": effect 1's scaled value
 * (7.61 x the level's spell scaling, 7,644 at level 85) is that damage over a weapon speed of 1 second times 100, so a
 * weapon of speed s deals that value x s / 100, 99 at speed 1.3 and 305.76 (the text's 306) at speed 4.0. The hit adds a
 * power term (ruling 4 of the shaman plan; see FlametongueCoefficient). Flametongue Attack (10444) is the school damage
 * that carries it.
 */

namespace Shaman
{
    /// Registers Flametongue Weapon's on-proc row and the aura-apply row of its equip spell (10400) on `registry`; answers
    /// 2, the rows registered.
    uint32 RegisterFlametongueWeapon(SpellHandlerRegistry& registry);

    /// The power term's coefficient of a hit at weapon speed 4.0 seconds: the 4.3.3 combat model's fit (0.1253) of the
    /// patch 4.0.6 rule "Flametongue Weapon damage now scales from attack power instead of spell power (for Enhancement
    /// shaman only)" with its roughly 20 percent cut; the 4.0.6 test realm's 0.154 is the upper bound. An Enhancement
    /// shaman's power is his attack power, any other shaman's his fire spell power. It is a ruling, not a client number.
    float FlametongueCoefficient();

    /// The damage of one Flametongue hit of a weapon of `delayMs` milliseconds (its speed): `scaledBase` (8024
    /// effect 1's scaled value) x speed / 100, plus FlametongueCoefficient() x speed / 4 x `power`; the whole damage
    /// rounded down; 0 for a weapon with no speed or a sum below 1.
    int32 FlametongueHit(uint32 delayMs, int32 scaledBase, int32 power);

    /// Whether the second Flametongue holder of a shaman keeps the aura at `eff`: effect 0 (the hit) alone. A second
    /// imbue adds its weapon's hits only, so the 5 percent damage (effect 1) and the crit (effect 2, which the glyph
    /// raises) stay with the first holder.
    bool FlametongueSecondHolderKeeps(SpellEffectIndex eff);

    /// The hand a swing of a proc event came from: the off hand for an event with the off-hand hit flag, else the main
    /// hand.
    WeaponAttackType FlametongueHand(uint32 procFlag);

    /// Whether `owner` is an Enhancement shaman: he holds a mastery spell of the melee tree among his talent trees
    /// (the tree's mastery passive stays only while that tree is his primary one).
    bool FlametongueUsesAttackPower(Unit const& owner);
}

#endif
