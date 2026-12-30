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

/// SkillDataRepository's row reads on the global WorldDatabase backed by fakes: every column of a
/// canned row lands in its member, typed as the loader read it.

#include "support/TestHarness.h"
#include "support/FakeDatabase.h"
#include "Database/DatabaseEnv.h"
#include "persistence/world/economy/SkillDataRepository.h"

#include <vector>

namespace
{
    /// The fakes on the global world database.
    struct Db
    {
        FakeConnection query;
        FakeConnection async;
        SqlResultQueue results;
        AttachedFakes attached;

        Db() : query(WorldDatabase), async(WorldDatabase), attached(WorldDatabase, &query, &async, &results)
        {
        }
    };
}

// Each column of a `skill_fishing_base_level` row lands in its member, and the rows come back in
// order.
TEST(SkillDataRepository_FishingBaseLevels)
{
    Db db;
    db.query.Answer("SELECT", FakeRows{
        FakeRow{"1000", "-1001"},
        FakeRow{"2000", "-2001"},
    });
    std::vector<FishingBaseLevelRow> rows = SkillDataRepository::QueryFishingBaseLevels();
    REQUIRE(rows.size() == 2);
    CHECK_EQ(rows[0].entry, 1000u);
    CHECK_EQ(rows[0].skill, -1001);
    CHECK_EQ(rows[1].entry, 2000u);
}

// Each column of a `skill_discovery_template` row lands in its member, and the rows come back in
// order.
TEST(SkillDataRepository_Discoveries)
{
    Db db;
    db.query.Answer("SELECT", FakeRows{
        FakeRow{"1000", "-1001", "-1002", "1003.5"},
        FakeRow{"2000", "-2001", "-2002", "2003.5"},
    });
    std::vector<SkillDiscoveryRow> rows = SkillDataRepository::QueryDiscoveries();
    REQUIRE(rows.size() == 2);
    CHECK_EQ(rows[0].spellId, 1000u);
    CHECK_EQ(rows[0].reqSpell, -1001);
    CHECK_EQ(rows[0].reqSkillValue, -1002);
    CHECK_EQ(rows[0].chance, 1003.5f);
    CHECK_EQ(rows[1].spellId, 2000u);
}

// Each column of a `skill_extra_item_template` row lands in its member, and the rows come back in
// order.
TEST(SkillDataRepository_ExtraItems)
{
    Db db;
    db.query.Answer("SELECT", FakeRows{
        FakeRow{"1000", "1001", "1002.5", "103"},
        FakeRow{"2000", "2001", "2002.5", "203"},
    });
    std::vector<SkillExtraItemRow> rows = SkillDataRepository::QueryExtraItems();
    REQUIRE(rows.size() == 2);
    CHECK_EQ(rows[0].spellId, 1000u);
    CHECK_EQ(rows[0].requiredSpecialization, 1001u);
    CHECK_EQ(rows[0].additionalCreateChance, 1002.5f);
    CHECK_EQ(rows[0].additionalMaxNum, uint8(103));
    CHECK_EQ(rows[1].spellId, 2000u);
}

// Each column of a `skill_perfect_item_template` row lands in its member.
TEST(SkillDataRepository_PerfectItems)
{
    Db db;
    db.query.Answer("SELECT", FakeRows{
        FakeRow{"1000", "1001", "1002.5"},
        FakeRow{"2000", "2001", "2002.5"},
    });
    std::vector<SkillPerfectItemRow> rows = SkillDataRepository::QueryPerfectItems();
    REQUIRE(rows.size() == 2);
    CHECK_EQ(rows[0].spellId, 1000u);
    CHECK_EQ(rows[0].perfectItemType, 1001u);
    CHECK_EQ(rows[0].perfectCreateChance, 1002.5f);
    CHECK_EQ(rows[1].spellId, 2000u);
}
