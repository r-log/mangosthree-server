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

#ifndef MANGOSSERVER_SPELLS_CLASSES_PALADIN_HOLY_BEACONOFLIGHT_H
#define MANGOSSERVER_SPELLS_CLASSES_PALADIN_HOLY_BEACONOFLIGHT_H

#include "spells/classes/paladin/Paladin.h"

/**
 * @file BeaconOfLight.h
 * @brief Beacon of Light (53563, Holy): the leaves of BeaconOfLight.cpp.
 *
 * The talent's aura (53563) sits on the holder and pulses the area aura 53651 on his raid. When a unit that holds 53651
 * is healed by the paladin who gave the holder his Beacon, the aura's proc casts the heal 53652 on the holder, from
 * him, with the paladin as the original caster. The heal copies the points of the heal as the paladin gave it, after
 * the crit and before the healed unit's own taken modifiers (OnProcContext::healBeforeTaken): all of a Holy Light's,
 * half of the other named heals' (Spells::BeaconShares). The 50 is the aura's own amount. A heal on the holder copies
 * nothing, and neither does a heal that is not in the table.
 */

namespace Paladin
{
    /// Registers Beacon of Light's proc row on `registry`; answers 1, the rows registered.
    uint32 RegisterBeaconOfLight(SpellHandlerRegistry& registry);

    /// The points of the copy: `auraPercent` percent of `shares` halves of `healBeforeTaken`, that is `auraPercent` x
    /// `shares` x `healBeforeTaken` / 100 worked out in 64 bits and cut to the largest int32; 0 for a percent or a heal
    /// that is not above 0.
    int32 BeaconCopy(int32 auraPercent, uint32 shares, uint32 healBeforeTaken);
}

#endif
