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

#ifndef MANGOSSERVER_SPELLS_CLASSES_DRUID_RESTORATION_REJUVENATION_H
#define MANGOSSERVER_SPELLS_CLASSES_DRUID_RESTORATION_REJUVENATION_H

#include "spells/classes/druid/Druid.h"

/**
 * @file Rejuvenation.h
 * @brief Rejuvenation (774) at its apply, and Timeslip for it and Regrowth (8936): the rows of Rejuvenation.cpp.
 *
 * A Rejuvenation that is put on a unit, or put on it again, does three things in this order. With tier 13's four pieces
 * (105770), on a chance of the bonus's effect 0, it gains the duration of a new cast's ticks once more, so a new one
 * lasts twice as long; a Regrowth takes the same chance. Gift of the
 * Earthmother's rank share of all its ticks and, with tier 8's four pieces (64760), one tick heal at once (64801).
 * Then Nature's Bounty counts the caster's Rejuvenations again. A saved aura that a login loads does none of it, and a
 * duration started again in place (Glyph of Regrowth) rolls nothing.
 */

namespace Druid
{
    /// The ticks an aura of `duration` ms deals every `period` ms: one that carries the rest of a running tick has one
    /// more than its whole periods. 0 for no duration or no period.
    uint32 TicksIn(int32 duration, int32 period);

    /// What Timeslip adds to an aura of `duration` ms: its whole periods of `period` ms, so a carried rest of a tick is
    /// not doubled. 0 for no duration or no period.
    int32 TimeslipExtra(int32 duration, int32 period);

    /// `percent` of what `ticks` ticks of `tick` heal together, cut to a whole number.
    int32 InstantPart(int32 tick, uint32 ticks, int32 percent);

    /// Registers the aura-apply rows of Rejuvenation and Regrowth on `registry`; answers 2, the rows registered.
    uint32 RegisterRejuvenation(SpellHandlerRegistry& registry);
}

#endif
