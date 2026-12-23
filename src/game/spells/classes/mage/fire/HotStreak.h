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

#ifndef MANGOSSERVER_SPELLS_CLASSES_MAGE_FIRE_HOTSTREAK_H
#define MANGOSSERVER_SPELLS_CLASSES_MAGE_FIRE_HOTSTREAK_H

#include "spells/classes/mage/Mage.h"
#include "spells/hooks/AuraHandle.h"

/**
 * @file HotStreak.h
 * @brief The leaves HotStreak.cpp defines for the files and tests that call them.
 */

namespace Mage
{
    /// Item - Mage T10 2P Bonus: the set bonus whose holder gets Pushing the Limit when his Hot Streak or Brain Freeze
    /// buff is used up.
    uint32 const ITEM_MAGE_T10_2P_BONUS = 70752;

    /// Pushing the Limit: the haste buff the set bonus gives.
    uint32 const PUSHING_THE_LIMIT = 70753;

    /// Counts a hit into `crits`, the crits in a row so far: a crit adds one, any other hit sets it to 0. True, with
    /// `crits` set back to 0, when the hit is the second crit in a row. Hot Streak's count; defined in HotStreak.cpp.
    bool CountCritInARow(int32& crits, bool crit);

    /// Hot Streak's chance, in percent, that one eligible crit makes the next Pyroblast instant, from the caster's sheet
    /// spell crit chance in percent: 95 less 2.73 times that chance, never below 0; a sheet chance below 0 counts as 0.
    /// Defined in HotStreak.cpp.
    float HotStreakChance(float sheetCritPercent);

    /// One eligible hit against the streak count `crits`: a non-crit clears it and answers false; a crit whose base roll
    /// passed clears it and answers true; otherwise the crit counts, and the second in a row clears the count and
    /// answers whether Improved Hot Streak's roll passed. Defined in HotStreak.cpp.
    bool HotStreakStep(int32& crits, bool crit, bool baseRollPassed, bool improvedRollPassed);

    /// Whether Hot Streak's buff, removed in `mode`, gives Pushing the Limit: only when the buff is used up (the
    /// default mode, in which casting Pyroblast! removes it) and its caster holds Item - Mage T10 2P Bonus. Defined in
    /// HotStreak.cpp.
    bool PushingTheLimitOnRemove(AuraRemoveMode mode, bool casterHasT10TwoPiece);
}

#endif
