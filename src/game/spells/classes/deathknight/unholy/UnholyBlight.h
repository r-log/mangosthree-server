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

#ifndef MANGOSSERVER_SPELLS_CLASSES_DEATHKNIGHT_UNHOLYBLIGHT_H
#define MANGOSSERVER_SPELLS_CLASSES_DEATHKNIGHT_UNHOLYBLIGHT_H

#include "spells/classes/deathknight/DeathKnight.h"

/**
 * @file UnholyBlight.h
 * @brief Unholy Blight: the ids and leaves of UnholyBlight.cpp.
 *
 * Unholy Blight is a talent of the Unholy tree (49194, a dummy whose effect holds 10). A Death Coil that damages an
 * enemy leaves Unholy Blight (50536) on it: that percent of the coil's damage as Shadow damage over 10 seconds, one
 * tick a second. The engine adds what was left of an earlier one to a new one and keeps the diseases of its target
 * from being dispelled. The ticks take no done bonus (the client's attribute), no critical strike (the client's
 * attribute) and, as a share of a hit that already took them, neither the target's damage-taken percents nor
 * resilience (Spells::ShareTakesNoTakenStep).
 */

namespace DeathKnight
{
    /// Registers the talent's check-proc row and on-proc row on `registry`; answers 2, the rows registered.
    uint32 RegisterUnholyBlight(SpellHandlerRegistry& registry);

    /// One of `ticks` equal ticks of `percent` of a Death Coil's `coil` damage, to the nearest point; 0 for no ticks.
    int32 UnholyBlightTick(uint32 coil, int32 percent, uint32 ticks);

    /// The talent and the damage over time it leaves on the coil's target.
    uint32 const UNHOLY_BLIGHT_TALENT = 49194;
    uint32 const UNHOLY_BLIGHT = 50536;
}

#endif
