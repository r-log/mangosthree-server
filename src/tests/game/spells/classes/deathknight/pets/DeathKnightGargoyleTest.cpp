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

/// Tests of deathknight/pets/Gargoyle.cpp: the AI's registration, the cast speed it takes of its master's haste, and
/// the double critical strike of its strike. The summon and the casts need a map: the scenarios judge them.

#include "support/TestHarness.h"
#include "spells/classes/deathknight/pets/Gargoyle.h"
#include "spells/data/tables/DamageTables.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "ai/CreatureAI.h"

#include <cstddef>

TEST(DeathKnightGargoyle_TheFileRegistersTheAiAndNoRow)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(DeathKnight::RegisterGargoyle(registry), uint32(0));
    CHECK_EQ(registry.Count(), std::size_t(0));
    CHECK(CreatureAIRepository::Instance().HasItem(DeathKnight::GARGOYLE_AI));
}

TEST(DeathKnightGargoyle_TheCastGetsFasterWithHasteButNeverUnderOneAndAHalfSeconds)
{
    CHECK_EQ(DeathKnight::GargoyleCastSpeed(1.0f), 1.0f);
    CHECK_EQ(DeathKnight::GargoyleCastSpeed(0.833f), 0.833f);
    CHECK_EQ(DeathKnight::GargoyleCastSpeed(0.5f), 0.75f);
    CHECK_EQ(DeathKnight::GargoyleCastSpeed(1.2f), 1.0f);    // a slow of the master's is not taken
}

TEST(DeathKnightGargoyle_ItsStrikeDoublesOnACriticalStrike)
{
    CHECK(Spells::CriticalDoubles(51963));
    CHECK(!Spells::CriticalDoubles(51962));
    CHECK(!Spells::CriticalDoubles(51964));
    CHECK(!Spells::CriticalDoubles(47632));
}
