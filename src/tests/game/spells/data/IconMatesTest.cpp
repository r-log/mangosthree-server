/**
 * MaNGOS is a full featured server for World of Warcraft, supporting
 * the following clients: 1.12.x, 2.4.3, 3.3.5a, 4.3.4a and 5.4.8
 *
 * Copyright (C) 2005-2026 MaNGOS <https://getmangos.eu>
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program. If not, see <https://www.gnu.org/licenses/>.
 *
 * World of Warcraft, and all World of Warcraft or Warcraft art, images,
 * and lore are copyrighted by Blizzard Entertainment, Inc.
 */

/// The same-icon rule of SpellMgr::IsNoStackSpellDueToSpell: the default icon names no family, and the pairs of
/// Spells::UnrelatedIconMates stand together.

#include "support/TestHarness.h"

#include "data/dbc/DBCStores.h"
#include "data/stores/ServerSpellStore.h"
#include "spells/data/SpellMgr.h"
#include "spells/data/tables/StackingTables.h"

namespace
{
    /// Two spells of `icon` under unused ids, with no effects and no class options.
    bool TwoOfOneIconTakeEachOtherOff(uint32 icon)
    {
        uint32 const first = 990201;
        uint32 const second = 990202;
        static ServerSpell rows[2];
        rows[0].Entry().ID = first;
        rows[0].Entry().SpellIconID = icon;
        rows[1].Entry().ID = second;
        rows[1].Entry().SpellIconID = icon;
        sSpellStore.SetEntry(first, &rows[0].Entry());
        sSpellStore.SetEntry(second, &rows[1].Entry());
        bool const answer = sSpellMgr.IsNoStackSpellDueToSpell(first, second);
        sSpellStore.SetEntry(first, NULL);
        sSpellStore.SetEntry(second, NULL);
        return answer;
    }
}

TEST(IconMates_TheDefaultIconNamesNoFamily)
{
    CHECK(!TwoOfOneIconTakeEachOtherOff(1));
    CHECK(TwoOfOneIconTakeEachOtherOff(990001));
}

TEST(IconMates_UnrelatedPairsStandTogetherInBothOrders)
{
    uint32 const pairs[][2] = { { 87154, 27813 }, { 91724, 64911 }, { 81782, 70940 }, { 93312, 93313 },
                                { 82733, 82736 }, { 19185, 339 }, { 64803, 19975 }, { 48518, 79244 }, { 2120, 88148 } };
    for (auto const& pair : pairs)
    {
        CHECK(Spells::UnrelatedIconMates(pair[0], pair[1]));
        CHECK(Spells::UnrelatedIconMates(pair[1], pair[0]));
    }
    CHECK(!Spells::UnrelatedIconMates(93312, 93312));
    CHECK(!Spells::UnrelatedIconMates(339, 19975));
    CHECK(!Spells::UnrelatedIconMates(2120, 2120));
    CHECK(!Spells::UnrelatedIconMates(88148, 88148));
}

TEST(IconMates_TheStunsOfOneIconAndThePairsSeenTogetherStand)
{
    for (uint32 spell : { 7922u, 20253u, 22703u, 61391u, 91797u })
    {
        CHECK(Spells::StandsBesideIconMates(spell));
    }
    uint32 const pairs[][2] = { { 120, 83301 }, { 120, 83302 }, { 44614, 68391 }, { 1953, 46989 }, { 57821, 63510 },
                                { 2584, 44535 }, { 65211, 65212 }, { 109860, 109861 } };
    for (auto const& pair : pairs)
    {
        CHECK(Spells::UnrelatedIconMates(pair[0], pair[1]));
        CHECK(Spells::UnrelatedIconMates(pair[1], pair[0]));
    }

    // Pyroblast and Pyroblast!: one a mage, so another mage's stands beside his (SharesCastersSlot)
    CHECK(Spells::SharesCastersSlot(11366, 92315));
    CHECK(Spells::SharesCastersSlot(92315, 11366));
}
