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

#ifndef MANGOSSERVER_SPELLS_CLASSES_SHAMAN_RESTORATION_NATURESBLESSING_H
#define MANGOSSERVER_SPELLS_CLASSES_SHAMAN_RESTORATION_NATURESBLESSING_H

#include "spells/classes/shaman/Shaman.h"

class Unit;

/**
 * @file NaturesBlessing.h
 * @brief Nature's Blessing (30867, 30868, 30869): the heals it raises on a target holding the shaman's Earth Shield:
 * the leaves of NaturesBlessing.cpp.
 *
 * The talent's effect 0 holds 6, 12 or 18 (its rank), and its mask names Healing Wave, Healing Surge and Chain Heal.
 * The 4.3 theorycraft's table adds Riptide (its direct heal and its HoT, checked when Riptide lands), Unleash Life and
 * Greater Healing Wave, "when the target holds the shaman's Earth Shield". NaturesBlessing.cpp registers a done-damage
 * row on each of those heals but Chain Heal's (ChainHeal.cpp holds that one); each multiplies the heal's done
 * multiplier by Shaman::NaturesBlessingMultiplier.
 */

namespace Shaman
{
    /// Registers Nature's Blessing's done rows on `registry`; answers the rows registered (5).
    uint32 RegisterNaturesBlessing(SpellHandlerRegistry& registry);

    /// The multiplier of a heal on a target: (100 + `rankPercent`) / 100 when the target holds the shaman's Earth
    /// Shield (`shielded`) and the rank is above 0; 1 otherwise.
    float NaturesBlessingMultiplier(int32 rankPercent, bool shielded);

    /// The same for `caster`'s heal on `victim`: the rank's percent is effect 0 of the best of Nature's Blessing's three
    /// ranks the caster holds, and `victim` is shielded when it holds Earth Shield (974) cast by `caster`.
    float NaturesBlessingMultiplier(Unit const& caster, Unit const& victim);
}

#endif
