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

/// A level criterion counts only the race and class Achievement_Criteria.dbc names for it.

#include "support/TestHarness.h"
#include "entities/player/achievements/AchievementMgr.h"
#include "data/dbc/DBCStructure.h"

TEST(AchievementCriteria_RaceAndClassConditions)
{
    AchievementCriteriaEntry open = {};
    CHECK(IsCriteriaForRaceAndClass(open, RACE_NIGHTELF, CLASS_HUNTER));

    // as criterion 14537 (Classy Humans, mage): race 25 and class 26 among its requirements
    AchievementCriteriaEntry humanMage = {};
    humanMage.moreRequirement[1] = ACHIEVEMENT_CRITERIA_REQUIRES_RACE;
    humanMage.moreRequirementValue[1] = RACE_HUMAN;
    humanMage.moreRequirement[2] = ACHIEVEMENT_CRITERIA_REQUIRES_CLASS;
    humanMage.moreRequirementValue[2] = CLASS_MAGE;

    CHECK(IsCriteriaForRaceAndClass(humanMage, RACE_HUMAN, CLASS_MAGE));
    CHECK(!IsCriteriaForRaceAndClass(humanMage, RACE_NIGHTELF, CLASS_MAGE));
    CHECK(!IsCriteriaForRaceAndClass(humanMage, RACE_HUMAN, CLASS_HUNTER));
}
