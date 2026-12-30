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

/// When a rising skill has spells to learn, and the character level a profession's rank asks for.
#include "support/TestHarness.h"
#include "data/stores/SkillRankRules.h"

TEST(SkillAutoLearnCrossesAnyValueNotOnlyMultiplesOfSeventyFive)
{
    SkillAutoLearnStore store;
    store.Add(SKILL_FIRST_AID, 40);
    store.Add(SKILL_FIRST_AID, 80);
    store.Add(SKILL_MINING, 75);

    CHECK(store.Crosses(SKILL_FIRST_AID, 39, 40));
    CHECK(store.Crosses(SKILL_FIRST_AID, 39, 45));
    CHECK(store.Crosses(SKILL_FIRST_AID, 79, 80));
    CHECK(!store.Crosses(SKILL_FIRST_AID, 40, 41));
    CHECK(!store.Crosses(SKILL_FIRST_AID, 38, 39));
    CHECK(!store.Crosses(SKILL_FIRST_AID, 80, 525));     // nothing above the last value
    CHECK(!store.Crosses(SKILL_COOKING, 1, 525));        // another line's values do not count
    CHECK(store.Crosses(SKILL_MINING, 74, 75));
    CHECK(!store.Crosses(SKILL_MINING, 75, 525));
}

TEST(ProfessionRankLevelsOfCookingAndFirstAid)
{
    CHECK_EQ(5u, ProfessionRankMinLevel(SKILL_COOKING, 1));
    for (uint32 rank = 2; rank <= 7; ++rank)
    {
        CHECK_EQ(0u, ProfessionRankMinLevel(SKILL_COOKING, rank));
    }
    CHECK_EQ(0u, ProfessionRankMinLevel(SKILL_FIRST_AID, 1));
    CHECK_EQ(0u, ProfessionRankMinLevel(SKILL_FIRST_AID, 2));
    CHECK_EQ(0u, ProfessionRankMinLevel(SKILL_FIRST_AID, 3));
    CHECK_EQ(35u, ProfessionRankMinLevel(SKILL_FIRST_AID, 4));
    CHECK_EQ(75u, ProfessionRankMinLevel(SKILL_FIRST_AID, 7));
}

TEST(ProfessionRankLevelsOfTheOthersAreUnchanged)
{
    CHECK_EQ(10u, ProfessionRankMinLevel(SKILL_ALCHEMY, 2));
    CHECK_EQ(0u, ProfessionRankMinLevel(SKILL_MINING, 2));
    CHECK_EQ(10u, ProfessionRankMinLevel(SKILL_FISHING, 7));
    CHECK_EQ(20u, ProfessionRankMinLevel(SKILL_ARCHAEOLOGY, 1));
    CHECK_EQ(0u, ProfessionRankMinLevel(SKILL_ALCHEMY, 8));
}
