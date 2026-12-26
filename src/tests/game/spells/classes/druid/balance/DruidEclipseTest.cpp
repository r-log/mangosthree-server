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
#include "spells/classes/druid/balance/Eclipse.h"
#include "spells/data/tables/StackingTables.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/hooks/AfterHitHook.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/AuraRemoveHook.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/HookKeys.h"
#include "spells/hooks/OnProcHook.h"
#include "support/SpellHandlerGolden.h"

#include <utility>

/**
 * @file DruidEclipseTest.cpp
 * @brief The Eclipse bar's energy (spells/classes/druid/balance/Eclipse.cpp): the way the bar travels, Euphoria's
 * reach, Wrath's third share and the rows.
 */

TEST(DruidEclipse_AMarkerDecidesTheWayAndTheBarsSideOtherwise)
{
    for (int32 bar : { -1, 0, 1 })
    {
        CHECK_EQ(Druid::EclipseWay(true, false, bar), int32(1));
        CHECK_EQ(Druid::EclipseWay(false, true, bar), int32(-1));
    }
    CHECK_EQ(Druid::EclipseWay(false, false, -1), int32(-1));
    CHECK_EQ(Druid::EclipseWay(false, false, 0), int32(1));
    CHECK_EQ(Druid::EclipseWay(false, false, 1), int32(1));
}

TEST(DruidEclipse_EuphoriaStopsPastThirtyFiveTowardTheNextEclipse)
{
    CHECK(Druid::EuphoriaMayDouble(false, 1, 35));
    CHECK(!Druid::EuphoriaMayDouble(false, 1, 36));
    CHECK(Druid::EuphoriaMayDouble(false, -1, -35));
    CHECK(!Druid::EuphoriaMayDouble(false, -1, -36));
    CHECK(!Druid::EuphoriaMayDouble(true, 1, 0));
    CHECK(!Druid::EuphoriaMayDouble(true, -1, 0));
}

TEST(DruidEclipse_EachThirdShareOfWrathIsOnePointMore)
{
    int32 counter = 0;
    for (int32 extra : { 0, 0, 1 })             // 13, 13, 14
    {
        Druid::WrathCount const count = Druid::CountWrath(counter, 1);
        CHECK_EQ(count.extra, extra);
        counter = count.counter;
    }
    CHECK_EQ(counter, int32(0));
    for (int32 extra : { 0, 1, 1 })
    {
        Druid::WrathCount const count = Druid::CountWrath(counter, 2);
        CHECK_EQ(count.extra, extra);
        counter = count.counter;
    }
    for (int n = 0; n < 3; ++n)
    {
        Druid::WrathCount const count = Druid::CountWrath(counter, 3);
        CHECK_EQ(count.extra, int32(1));
        CHECK_EQ(count.counter, counter);
    }
}

TEST(DruidEclipse_TheRowsAreTheNukesTheEclipsesAndTheWildhideBonus)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Druid::RegisterEclipse(registry), uint32(8));
    CHECK_EQ(registry.Count(), std::size_t(8));
    std::pair<uint32, uint32> const keys[] =
    {
        { AfterHitHook::Key, 5176 }, { AfterHitHook::Key, 78674 },
        { AuraApplyHook::Key, 48517 }, { AuraApplyHook::Key, 48518 },
        { AuraRemoveHook::Key, 48517 }, { AuraRemoveHook::Key, 48518 },
        { CheckProcHook::Key, 46832 }, { OnProcHook::Key, 46832 },
    };
    for (std::pair<uint32, uint32> const& key : keys)
    {
        CHECK(SpellHandlerGolden::Holds(key));
    }
    CHECK(registry.Find<AfterHitHook>(5176) != NULL);
    CHECK(registry.Find<OnProcHook>(46832) != NULL);
}

TEST(DruidEclipse_EclipseSolarStandsBesideItsVisual)
{
    CHECK(Spells::StandsBesideIconMates(48517));
    CHECK(Spells::StandsBesideIconMates(93430));
}

TEST(DruidEclipse_TheDirectionMarkersStandBesideASpeedBuffsMarker)
{
    CHECK(Spells::StandsBesideIconMates(67483));
    CHECK(Spells::StandsBesideIconMates(67484));
    CHECK(!Spells::StandsBesideIconMates(96223));
}
