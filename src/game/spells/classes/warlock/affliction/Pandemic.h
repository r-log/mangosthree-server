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

#ifndef MANGOSSERVER_SPELLS_CLASSES_WARLOCK_PANDEMIC_H
#define MANGOSSERVER_SPELLS_CLASSES_WARLOCK_PANDEMIC_H

#include "spells/classes/warlock/Warlock.h"

struct SpellEntry;

/**
 * @file Pandemic.h
 * @brief Pandemic's refresh (92931): the leaves of Pandemic.cpp.
 *
 * The client's text of Pandemic (85099, 85100) reads "Your Drain Soul has a $s1% chance to refresh the duration of your
 * Unstable Affliction spell when dealing damage on targets below 25% health": the talent's first effect, a dummy effect,
 * holds the chance (50, 100). The client's data has the script spell 92931, a script effect at the enemy of the same
 * shape as Everlasting Affliction's 47422, that no spell or aura triggers, so the server casts it. Pandemic.cpp
 * registers one row, the dummy-effect row of 92931: the warlock's Unstable Affliction (30108) on the target takes
 * AuraHandle::Refresh, the backlash a dispel of it casts is reckoned again with the warlock's spell power of now
 * (UnstableAffliction.cpp keeps it in the holder's script word), and the effect ends there. DrainSoul.cpp rolls the
 * chance at each damaging tick of Drain Soul at a victim below the percent of its third effect and casts 92931 at the
 * victim.
 */

namespace Warlock
{
    /// Registers Pandemic's row on `registry`: the dummy-effect row of 92931; answers 1, the rows registered.
    uint32 RegisterPandemic(SpellHandlerRegistry& registry);

    /// The percent chance of the refresh for the ranks `knowsRank2` (85100) and `knowsRank1` (85099) say the warlock
    /// knows: the first effect of the highest rank known, as the client's data holds it (100 and 50). 0 for neither, and
    /// 0 for a rank the data lacks. The ranks are talents whose first effect is a dummy effect, not an aura, so the
    /// warlock's spell book tells the rank (Unit::HasSpell).
    int32 PandemicChance(bool knowsRank2, bool knowsRank1);

    /// The percent chance of the refresh for the ranks `warlock` knows (PandemicChance of his spell book's 85100 and
    /// 85099).
    int32 PandemicChanceOf(Unit const& warlock);

    /// Refreshes `holder`, `warlock`'s Unstable Affliction `spell` on `target` (AuraHandle::Refresh), and, as the refresh
    /// re-read his numbers (his spell power in the tick's amount), re-reckons the backlash a dispel will cast, which the
    /// holder keeps in the script word of its periodic effect (Warlock::ReckonUnstableAfflictionBacklash, as the
    /// holder's application reckoned it).
    void RefreshUnstableAffliction(Unit& warlock, Unit& target, SpellAuraHolder& holder, SpellEntry const& spell);

    /// Whether a victim with `health` of `maxHealth` is below `percent` of its maximum, strictly: `health` x 100 <
    /// `maxHealth` x `percent` (2499 of 10000 is below 25, 2500 is not). False for a maximum of 0 and for a percent of 0
    /// or less. Drain Soul's own double damage reads the same percent "at or below" (DrainSoulExecuteFactor).
    bool PandemicBelow(uint32 health, uint32 maxHealth, int32 percent);
}

#endif
