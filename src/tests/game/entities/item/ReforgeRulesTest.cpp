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

// What the reforger allows, moves and charges, as the 4.3.4 client's window computes it.

#include "support/TestHarness.h"
#include "data/dbc/DBCStructure.h"
#include "entities/item/ReforgeRules.h"

using ReforgeRules::Refusal;

namespace
{
    ItemReforgeEntry const kForty = { 1, 32, 0.4f, 49, 1.0f };
}

TEST(ReforgeRules_AmountsAreCutToWholeNumbersOneAfterTheOther)
{
    ReforgeRules::Amounts const a = ReforgeRules::Moved(129, 0.4f, 1.0f);
    CHECK_EQ(a.removed, 51);
    CHECK_EQ(a.added, 51);
    ReforgeRules::Amounts const b = ReforgeRules::Moved(9, 0.4f, 0.5f);
    CHECK_EQ(b.removed, 3);
    CHECK_EQ(b.added, 1);
}

TEST(ReforgeRules_AnItemBelowLevel200IsRefused)
{
    CHECK(ReforgeRules::Check(199, 100, 0, kForty) == Refusal::ItemTooLow);
    CHECK(ReforgeRules::Check(200, 100, 0, kForty) == Refusal::None);
}

TEST(ReforgeRules_TheStatsDecide)
{
    CHECK(ReforgeRules::Check(359, 0, 0, kForty) == Refusal::NoSourceStat);
    CHECK(ReforgeRules::Check(359, 100, 50, kForty) == Refusal::HasTargetStat);
    CHECK(ReforgeRules::Check(359, 2, 0, kForty) == Refusal::NothingMoved);
    CHECK(ReforgeRules::Check(359, 3, 0, kForty) == Refusal::None);
}

TEST(ReforgeRules_TheCostIsTheSellPriceWithAFloorAndAPriceForNone)
{
    CHECK_EQ(ReforgeRules::Cost(0), 100000u);
    CHECK_EQ(ReforgeRules::Cost(1), 10000u);
    CHECK_EQ(ReforgeRules::Cost(10000), 10000u);
    CHECK_EQ(ReforgeRules::Cost(123456), 123456u);
}
