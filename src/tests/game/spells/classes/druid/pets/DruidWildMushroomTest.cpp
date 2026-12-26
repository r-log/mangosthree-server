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

#include "support/TestHarness.h"
#include "spells/classes/druid/pets/WildMushroom.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/hooks/AfterCastHook.h"
#include "spells/hooks/DummyEffectHook.h"
#include "spells/hooks/EffectValueHook.h"
#include "support/SpellHandlerGolden.h"

#include <utility>
#include <vector>

/**
 * @file DruidWildMushroomTest.cpp
 * @brief Wild Mushroom (spells/classes/druid/pets/WildMushroom.cpp): which mushrooms a new one takes away, and the
 * rows of the summon and the detonation.
 */

namespace
{
    ObjectGuid MushroomGuid(uint32 counter)
    {
        return ObjectGuid(HIGHGUID_UNIT, uint32(47649), counter);
    }
}

TEST(DruidWildMushroom_UpToThreeAllStay)
{
    CHECK(Druid::MushroomsOver({ { MushroomGuid(1), false }, { MushroomGuid(2), false } }, 3).empty());
    CHECK(Druid::MushroomsOver({ { MushroomGuid(1), false }, { MushroomGuid(2), false }, { MushroomGuid(3), false } },
                               3).empty());
}

TEST(DruidWildMushroom_TheOldestGoFirst)
{
    std::vector<ObjectGuid> const over = Druid::MushroomsOver(
        { { MushroomGuid(9), false }, { MushroomGuid(4), false }, { MushroomGuid(7), false },
          { MushroomGuid(2), false }, { MushroomGuid(5), false } }, 3);
    CHECK_EQ(over.size(), std::size_t(2));
    CHECK(over.size() == 2 && over[0] == MushroomGuid(2));
    CHECK(over.size() == 2 && over[1] == MushroomGuid(4));
}

TEST(DruidWildMushroom_ASpentOneIsNotCounted)
{
    CHECK(Druid::MushroomsOver({ { MushroomGuid(1), true }, { MushroomGuid(2), false }, { MushroomGuid(3), false },
                                 { MushroomGuid(4), false } }, 3).empty());
}

TEST(DruidWildMushroom_TheSummonAndTheDetonationHaveTheirRows)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Druid::RegisterWildMushroom(registry), uint32(3));
    CHECK_EQ(registry.Count(), std::size_t(3));

    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(game.Find<EffectValueHook>(88747) != NULL);
    CHECK(game.Find<AfterCastHook>(88747) != NULL);
    CHECK(game.Find<DummyEffectHook>(88751) != NULL);
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(EffectValueHook::Key), uint32(88747))));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AfterCastHook::Key), uint32(88747))));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(DummyEffectHook::Key), uint32(88751))));
}
