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

#ifndef MANGOSSERVER_SPELLS_CLASSES_WARLOCK_SEARINGPAIN_H
#define MANGOSSERVER_SPELLS_CLASSES_WARLOCK_SEARINGPAIN_H

#include "spells/classes/warlock/Warlock.h"

/**
 * @file SearingPain.h
 * @brief Searing Pain (5676), Improved Searing Pain (17927, 17929) and the Soulburn: Searing Pain aura (79440): the
 * leaves of SearingPain.cpp.
 *
 * Improved Searing Pain's text reads "Increases the critical strike chance of your Searing Pain spell by $s1% on targets
 * at or below $17927s2% health": its first effect is a dummy aura whose base points hold the percent (20 and 40 at its two
 * ranks), the first rank's second effect, which has no effect type, the 25. Searing Pain's text reads "Soulburn:
 * Increases the critical effect chance of your next Searing Pain by 100%, and your subsequent Searing Pain casts by
 * $79440s1% for $79440d": under Soulburn (74434) the cast's critical chance gains 100 (sure, whatever his own), and once
 * the cast has landed Soulburn is used up and the warlock casts 79440 at himself, a spell modifier of +50 on the critical
 * chance of Searing Pain for 6 s with no charge, which the engine's spell modifiers apply as they are. The hotfix of
 * 2010-12-13 reads "does not consume Soul Burn until it lands": a miss never reaches the after-hit row, so Soulburn stays.
 * SearingPain.cpp registers two rows, the crit-chance row and the after-hit row of 5676: the first adds the rank's
 * amount while the victim is at or below the percent of health (Warlock::AtOrBelowPercent, inclusive, read at the roll)
 * and the 100 while the caster holds Soulburn; the second, for a landed hit, uses Soulburn up
 * (Warlock::ConsumeSoulburn) and casts 79440 when it held it. The Soulburn.h file comment names Searing Pain among the
 * spells that use Soulburn up.
 */

namespace Warlock
{
    /// Registers Searing Pain's rows on `registry`: the crit-chance row and the after-hit row of 5676; answers 2, the
    /// rows registered.
    uint32 RegisterSearingPain(SpellHandlerRegistry& registry);

    /// The percent of health at or below which Improved Searing Pain acts: the second effect of its first rank in the
    /// client's data (25); 0 when the data lacks it.
    int32 ImprovedSearingPainThreshold();

    /// The crit chance Searing Pain gains: `rankAmount` (Improved Searing Pain's first effect, 20 or 40; 0 without the
    /// talent) while the victim is at or below the talent's percent of its health (`atOrBelowThreshold`), and 100 while
    /// the caster holds Soulburn (`soulburn`), the two added; never below 0.
    int32 SearingPainCritBonus(int32 rankAmount, bool atOrBelowThreshold, bool soulburn);
}

#endif
