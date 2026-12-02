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

#ifndef MANGOSSERVER_SPELLS_CLASSES_WARLOCK_DECIMATION_H
#define MANGOSSERVER_SPELLS_CLASSES_WARLOCK_DECIMATION_H

#include "spells/classes/warlock/Warlock.h"

/**
 * @file Decimation.h
 * @brief Decimation (63156, 63158): the leaf of Decimation.cpp.
 *
 * The client's text of Decimation reads "When you Shadowbolt, Incinerate or Soul Fire a target that is at or below $s2%
 * health, the cast time of your Soul Fire spell is reduced by $s1% for $63165d": the talent's first effect is the proc
 * that casts the buff (63165 for the first rank, 63167 for the second, 10 seconds) and its second, a dummy effect, holds
 * the health percent (25). Decimation.cpp registers one row, the check-proc row of both ranks, which lets only a hit at a
 * victim at or below that percent through; the victim's health is read when the event is made, before the hit's own
 * damage, as it was.
 */

namespace Warlock
{
    /// Registers Decimation's row on `registry`: the check-proc row of 63156 and 63158; answers 2, the rows registered.
    uint32 RegisterDecimation(SpellHandlerRegistry& registry);

    /// Whether a victim of `health` of `maxHealth` is low enough for Decimation: at or below `percent` percent of its
    /// maximum (AtOrBelowPercent: 2500 of 10000 at 25, not 2501); false for a maximum of 0.
    bool DecimationTakes(uint32 health, uint32 maxHealth, int32 percent);
}

#endif
