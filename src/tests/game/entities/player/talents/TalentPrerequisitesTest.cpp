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

/// A talent asks for every prerequisite Talent.dbc names, not only the first.

#include "support/TestHarness.h"
#include "entities/player/talents/TalentPrerequisites.h"

#include <map>

TEST(HasTalentPrerequisites_AllThreeSlots)
{
    TalentEntry talent = {};
    talent.PrereqTalent[0] = 10;
    talent.PrereqRank[0] = 0;
    talent.PrereqTalent[1] = 11;
    talent.PrereqRank[1] = 2;
    talent.PrereqTalent[2] = 12;
    talent.PrereqRank[2] = 1;

    std::map<uint32, int32> ranks;
    auto known = [&ranks](uint32 id) -> int32 { return ranks.count(id) ? ranks[id] : -1; };

    CHECK(!HasTalentPrerequisites(talent, known));
    ranks[10] = 0;
    CHECK(!HasTalentPrerequisites(talent, known));
    ranks[11] = 1;
    CHECK(!HasTalentPrerequisites(talent, known));
    ranks[11] = 2;
    CHECK(!HasTalentPrerequisites(talent, known));
    ranks[12] = 1;
    CHECK(HasTalentPrerequisites(talent, known));

    TalentEntry const free = {};
    CHECK(HasTalentPrerequisites(free, known));
}
