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

/// Tests of priest/shadow/Phantasm.cpp: Phantasm's chance by rank, its roll and the rank a priest holds, and Fade's
/// row, which does nothing at the call before the add. The scripts run on bare Creatures (update fields allocated;
/// no world, map, template or AI); the spells whose effects a test reads are rows of the test's own, put into the
/// spell store by the test that reads them and taken out again. The removal of the snares and roots needs a map:
/// scenario 1243 records it in play.

#include "support/TestHarness.h"
#include "spells/classes/priest/shadow/Phantasm.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/auras/SpellAuras.h"
#include "game/spells/classes/priest/PriestTestHelpers.h"

using namespace PriestTests;

namespace
{
    StoredSpell s_rankOne;
    StoredSpell s_rankTwo;

    // The client's two ranks of Phantasm: effect 0 of 50 and 100.
    void StoreRanks()
    {
        s_rankOne.Store(PHANTASM_RANK_1, 50, 0, 0);
        s_rankTwo.Store(PHANTASM_RANK_2, 100, 0, 0);
    }

    void ForgetRanks()
    {
        s_rankOne.Forget(PHANTASM_RANK_1);
        s_rankTwo.Forget(PHANTASM_RANK_2);
    }
}

TEST(PriestShadowControl_APhantasmRanksChanceIsItsEffectZero)
{
    // Without the spells in the store there is none.
    ForgetRanks();
    CHECK_EQ(Priest::PhantasmChance(PHANTASM_RANK_1), int32(0));
    CHECK_EQ(Priest::PhantasmChance(PHANTASM_RANK_2), int32(0));

    // The client's numbers: 50 and 100 percent; no other spell is a rank, Fade among them.
    StoreRanks();
    CHECK_EQ(Priest::PhantasmChance(PHANTASM_RANK_1), int32(50));
    CHECK_EQ(Priest::PhantasmChance(PHANTASM_RANK_2), int32(100));
    CHECK_EQ(Priest::PhantasmChance(FADE), int32(0));
    CHECK_EQ(Priest::PhantasmChance(0), int32(0));
    ForgetRanks();
}

TEST(PriestShadowControl_ThePhantasmRankAPriestHoldsIsTheHigherOfTheTwo)
{
    BareCreature priest;
    CHECK_EQ(Priest::PhantasmRank(priest), uint32(0));
    HolderStorage first, second;
    Hold(priest, PHANTASM_RANK_1, first);
    CHECK_EQ(Priest::PhantasmRank(priest), PHANTASM_RANK_1);
    Hold(priest, PHANTASM_RANK_2, second);
    CHECK_EQ(Priest::PhantasmRank(priest), PHANTASM_RANK_2);
}

TEST(PriestShadowControl_ARollBelowPhantasmsChanceFreesHimAndAHundredPercentDrawsNone)
{
    // A roll of 0 to 99 frees him below the chance: at 50, the rolls 0 to 49 and no other.
    for (int32 roll = 0; roll < 100; ++roll)
    {
        CHECK_EQ(Priest::PhantasmRolls(50, roll), roll < 50);
        CHECK(Priest::PhantasmRolls(100, roll));
        CHECK(Priest::PhantasmRolls(120, roll));
        CHECK(!Priest::PhantasmRolls(0, roll));
        CHECK(!Priest::PhantasmRolls(-50, roll));
    }
}

TEST(PriestShadowControl_FadesRowDoesNothingBeforeTheAddAndOnAPriestWithNoRank)
{
    SpellHandlerRegistry registry;
    Priest::RegisterPhantasm(registry);
    StoreRanks();
    SpellRowStorage row;
    HolderStorage storage;
    BareCreature priest;

    // No rank: Continue, the chance 0 draws nothing and nothing is removed (a removal would walk the unit's holders
    // and need a map).
    AuraApplyContext plain(priest, &priest, SpellRow(row, FADE), AuraHandle(EmptyHolder(storage)), true);
    CHECK(registry.Dispatch<AuraApplyHook>(FADE, plain).IsContinue());

    // The call before the add does nothing for a priest of the second rank either: it does not read the unit's holders.
    HolderStorage rank;
    Hold(priest, PHANTASM_RANK_2, rank);
    AuraApplyContext before(priest, &priest, SpellRow(row, FADE), AuraHandle(EmptyHolder(storage)), false);
    CHECK(registry.Dispatch<AuraApplyHook>(FADE, before).IsContinue());
    ForgetRanks();
}
