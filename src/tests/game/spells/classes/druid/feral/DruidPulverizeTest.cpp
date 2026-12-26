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
#include "spells/classes/druid/feral/Pulverize.h"
#include "spells/data/tables/StackingTables.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/hooks/AfterHitHook.h"
#include "spells/hooks/EffectValueHook.h"
#include "support/SpellHandlerGolden.h"

#include <utility>

/**
 * @file DruidPulverizeTest.cpp
 * @brief Pulverize (spells/classes/druid/feral/Pulverize.cpp): its two rows, the damage and the critical strike chance
 * each Lacerate application is worth, and the buff's place beside the auras of its icon.
 */

TEST(DruidPulverize_ItsSpellHasTheValueAndTheAfterHitRow)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Druid::RegisterPulverize(registry), uint32(2));
    CHECK_EQ(registry.Count(), std::size_t(2));

    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(registry.Find<EffectValueHook>(80313) != NULL);
    CHECK(game.Find<EffectValueHook>(80313) != NULL);
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(EffectValueHook::Key), uint32(80313))));
    CHECK(registry.Find<AfterHitHook>(80313) != NULL);
    CHECK(game.Find<AfterHitHook>(80313) != NULL);
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AfterHitHook::Key), uint32(80313))));
}

TEST(DruidPulverize_EachApplicationAddsSixtyPercentOfTheThirdEffect)
{
    CHECK_EQ(Druid::PulverizeFlat(2706, 60, 0), 0);
    CHECK_EQ(Druid::PulverizeFlat(2706, 60, 1), 1624);
    CHECK_EQ(Druid::PulverizeFlat(2706, 60, 3), 4871);
    CHECK_EQ(Druid::PulverizeCrit(3, 0), 0);
    CHECK_EQ(Druid::PulverizeCrit(3, 3), 9);
    CHECK_EQ(Druid::PulverizeCrit(6, 3), 18);
}

TEST(DruidPulverize_TheBuffStandsBesideTheAurasOfItsIcon)
{
    CHECK(Spells::StandsBesideIconMates(80951));
}
