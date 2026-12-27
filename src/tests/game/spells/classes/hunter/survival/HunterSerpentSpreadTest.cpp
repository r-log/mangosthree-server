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

/// Tests of survival/SerpentSpread.cpp and of how the three stings stand on a unit.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "spells/classes/hunter/survival/SerpentSpread.h"
#include "data/stores/ServerSpellStore.h"
#include "spells/data/tables/StackingTables.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/hooks/AfterHitHook.h"
#include "spells/hooks/SelectTargetsHook.h"

#include <cstddef>
#include <utility>

TEST(HunterSerpentSpread_TheLongStingIsRaisedToTheShortOnesTime)
{
    CHECK_EQ(Hunter::SpreadRaise(2000, 9000), 7000);
    CHECK_EQ(Hunter::SpreadRaise(9000, 9000), 0);
    CHECK_EQ(Hunter::SpreadRaise(12000, 9000), 0);
    CHECK_EQ(Hunter::SpreadRaise(0, 6000), 6000);
    CHECK_EQ(Hunter::SpreadRaise(-1, 6000), 0);
}

TEST(HunterSerpentSpread_AHunterHasOneOfTheThreeStings)
{
    for (uint32 first : { 1978u, 88453u, 88466u })
    {
        for (uint32 second : { 1978u, 88453u, 88466u })
        {
            CHECK_EQ(Spells::SharesCastersSlot(first, second), first != second);
        }
    }
    CHECK(!Spells::SharesCastersSlot(1978, 8921));
    CHECK(!Spells::SharesCastersSlot(88466, 19386));
}

TEST(HunterSerpentSpread_TwoHuntersShortStingsStandTogether)
{
    for (uint32 spellId : { 88453u, 88466u })
    {
        ServerSpell row;
        row.Entry().ID = spellId;
        CHECK(Spells::StandsPerCaster(row.Entry()));
    }
}

TEST(HunterSerpentSpread_TheStingsAndAspectsAreTold)
{
    for (uint32 spellId : { 1978u, 19386u, 24131u, 24640u, 26180u, 31407u, 31975u, 35511u, 36984u, 37551u, 38859u,
                            38914u, 39182u, 39413u, 40411u, 41186u, 82844u, 88453u, 88466u, 95466u, 97153u })
    {
        CHECK_EQ(Spells::HunterSpellSpecific(spellId), SPELL_STING);
    }
    for (uint32 spellId : { 5118u, 13159u, 13165u, 20043u, 82661u })
    {
        CHECK_EQ(Spells::HunterSpellSpecific(spellId), SPELL_ASPECT);
    }
    CHECK_EQ(Spells::HunterSpellSpecific(53301), SPELL_NORMAL);
    CHECK(Spells::StandsBesideIconMates(67801));
}

TEST(HunterSerpentSpread_TheFileHoldsItsRowsInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Hunter::RegisterSerpentSpread(registry), uint32(2));
    CHECK_EQ(registry.Count(), std::size_t(2));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(registry.Find<AfterHitHook>(2643) != NULL);
    CHECK(game.Find<AfterHitHook>(2643) == registry.Find<AfterHitHook>(2643));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AfterHitHook::Key), uint32(2643))));
    CHECK(registry.Find<SelectTargetsHook>(88453) != NULL);
    CHECK(game.Find<SelectTargetsHook>(88453) == registry.Find<SelectTargetsHook>(88453));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(SelectTargetsHook::Key), uint32(88453))));
}
