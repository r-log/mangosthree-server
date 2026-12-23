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

#ifndef MANGOSSERVER_SPELLS_CLASSES_WARLOCK_CONFLAGRATE_H
#define MANGOSSERVER_SPELLS_CLASSES_WARLOCK_CONFLAGRATE_H

#include "spells/classes/warlock/Warlock.h"

/**
 * @file Conflagrate.h
 * @brief Conflagrate (17962): the leaves of Conflagrate.cpp.
 *
 * Patch 4.0.1 gave Conflagrate the text "Instantly deals fire damage equal to 60% of your Immolate's periodic damage on
 * the target", and Glyph of Conflagrate (56235) a redesign as a glyph that "Reduces the cooldown of your Conflagrate by 2
 * sec": nothing is consumed. The client's data holds the 60 as the base points of Conflagrate's second effect, which has
 * no effect type, and a placeholder 1 as the base points of its first, the hit. Conflagrate.cpp registers one row, the
 * effect-value row of 17962 at its first effect: the hit is the warlock's own Immolate on the target as it ticks (its
 * third effect's amount, which holds the warlock's done side, taken once at the apply) times the ticks of a whole Immolate
 * (its whole duration over its period, the ticks haste adds included) times that percent. Spells::DamageTakesNoDoneBonus
 * names 17962, so the hit takes no done side a second time. The cast check, which needs the warlock's Immolate on the
 * target, is the aura state Spells::HolderAuraState gives Immolate (UnitAuras::HasAuraStateForCaster).
 */

namespace Warlock
{
    /// Registers Conflagrate's row on `registry`: the effect-value row of 17962; answers 1, the rows registered.
    uint32 RegisterConflagrate(SpellHandlerRegistry& registry);

    /// The ticks of a whole damage over time that lasts `maxDuration` milliseconds at one tick every `period`: the
    /// duration over the period, the fraction cut off; 0 for a duration or a period of 0 or less (a holder that does not
    /// run out holds -1).
    uint32 WholeTicks(int32 maxDuration, int32 period);

    /// Conflagrate's hit: `percent` of the `ticks` ticks of `tick` each, the fraction cut off; 0 for a tick, a count or a
    /// percent of 0 or less, and no more than the largest int32.
    int32 ConflagrateDamage(int32 tick, uint32 ticks, int32 percent);
}

#endif
