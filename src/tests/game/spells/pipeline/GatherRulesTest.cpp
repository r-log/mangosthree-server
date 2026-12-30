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

/// Tests of spells/pipeline/GatherRules.h: the skill a corpse needs to be skinned. Scenarios 4526 and 4527 read
/// it in play.

#include "support/TestHarness.h"

#include "spells/pipeline/GatherRules.h"

TEST(Gather_SkinningSkillFollowsTheTable)
{
    CHECK_EQ(Spells::SkinningSkillNeeded(1, 0), uint32(1));
    CHECK_EQ(Spells::SkinningSkillNeeded(10, 0), uint32(1));
    CHECK_EQ(Spells::SkinningSkillNeeded(11, 0), uint32(10));
    CHECK_EQ(Spells::SkinningSkillNeeded(20, 0), uint32(100));
    CHECK_EQ(Spells::SkinningSkillNeeded(21, 0), uint32(105));
    CHECK_EQ(Spells::SkinningSkillNeeded(73, 0), uint32(365));
    uint32 const from74[] = { 375, 385, 395, 405, 415, 425, 435, 440, 445, 450, 470, 490, 510, 530 };
    for (uint32 i = 0; i < 14; ++i)
    {
        CHECK_EQ(Spells::SkinningSkillNeeded(74 + i, 0), from74[i]);
    }
    CHECK_EQ(Spells::SkinningSkillNeeded(88, 52498), uint32(530));
    CHECK_EQ(Spells::SkinningSkillNeeded(88, Spells::kSkinningNefarianEntry), uint32(550));
}
