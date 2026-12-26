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
#include "spells/classes/druid/restoration/Lifebloom.h"
#include "spells/data/tables/ClassSpellTables.h"
#include "spells/data/tables/HealTables.h"
#include "spells/data/tables/TargetingTables.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/hooks/CritChanceHook.h"
#include "spells/hooks/DummyAuraHook.h"
#include "support/SpellHandlerGolden.h"

#include <utility>

/**
 * @file DruidLifebloomTest.cpp
 * @brief Lifebloom (spells/classes/druid/restoration/Lifebloom.cpp): its rows, one target, dispel bloom, share
 * and the bloom's sums.
 */

TEST(DruidLifebloom_BothSpellsHaveTheDummyAuraRowAndTheBloomItsCritRow)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Druid::RegisterLifebloom(registry), uint32(3));
    CHECK_EQ(registry.Count(), std::size_t(3));
    CHECK(registry.Find<CritChanceHook>(33778) != NULL);
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(CritChanceHook::Key), uint32(33778))));

    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    for (uint32 spell : { 33763u, 94447u })
    {
        CHECK(registry.Find<DummyAuraHook>(spell) != NULL);
        CHECK(game.Find<DummyAuraHook>(spell) != NULL);
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(DummyAuraHook::Key), spell)));
    }
}

TEST(DruidLifebloom_TheBloomTakesSpellPowerForEachStack)
{
    // the coefficients of effect 1 of 33763 and of 94447
    CHECK_EQ(Druid::LifebloomShare(1000, 0.284f), int32(284));
    CHECK_EQ(Druid::LifebloomShare(1000, 0.355f), int32(355));
    CHECK_EQ(Druid::LifebloomShare(0, 0.284f), int32(0));
    CHECK_EQ(Druid::LifebloomShare(-100, 0.284f), int32(0));
}

TEST(DruidLifebloom_OneTargetUnlessInTreeOfLife)
{
    CHECK_EQ(AuraTargetLimit(33763), uint32(1));
    CHECK_EQ(AuraTargetLimitLiftedBy(33763), uint32(33891));
    // Tree of Life's own Lifebloom counts with it, under the same lift; no other limited spell has a lift
    CHECK_EQ(AuraTargetLimit(94447), uint32(1));
    CHECK_EQ(AuraTargetLimitLiftedBy(94447), uint32(33891));
    CHECK_EQ(AuraTargetLimitLiftedBy(44457), uint32(0));
}

TEST(DruidLifebloom_ADispelBloomsIt)
{
    CHECK_EQ(Spells::DispelBloomOf(33763), uint32(33778));
    CHECK_EQ(Spells::DispelBloomOf(94447), uint32(33778));
    CHECK_EQ(Spells::DispelBloomOf(33778), uint32(0));
    CHECK_EQ(Spells::DispelBloomOf(774), uint32(0));
}

TEST(DruidLifebloom_TheAuraHoldsBaseAndShareForEachStackWithGiftOfNature)
{
    // three stacks of 1847 and 2840 of spell power share, with 25 percent and without
    CHECK_EQ(Druid::HeldBloom(1847, 10000, 0.284f, 3, 25), int32(17576));
    CHECK_EQ(Druid::HeldBloom(1847, 10000, 0.284f, 3, 0), int32(14061));
    // to the nearest whole: 3618 x 1.25 = 4522.5
    CHECK_EQ(Druid::HeldBloom(3618, 0, 0.284f, 1, 25), int32(4523));
    CHECK_EQ(Druid::HeldBloom(1847, 10000, 0.284f, 0, 25), int32(0));
}

TEST(DruidLifebloom_TheBloomTakesTheSummedPercentsAndTheMultiplier)
{
    // the two blooms of the retail 4.3.4 sniff (build 15595, 2012-05-28): 17 and 6 percent over the held amounts
    CHECK_EQ(Druid::BloomHeal(13881, 17.0f, 1.0f), int32(16241));
    CHECK_EQ(Druid::BloomHeal(4523, 6.0f, 1.0f), int32(4794));
    CHECK_EQ(Druid::BloomHeal(17576, 15.0f, 1.0f), int32(20212));
    CHECK_EQ(Druid::BloomHeal(1000, 0.0f, 1.15f), int32(1150));
    CHECK_EQ(Druid::BloomHeal(0, 15.0f, 1.15f), int32(0));
}

TEST(DruidLifebloom_TheBloomIsASpellHealThatTakesNoDoneBonusAgain)
{
    CHECK(Spells::HealActsAsSpellHeal(33778));
    CHECK(Spells::HealTakesNoDoneBonus(33778));
}
