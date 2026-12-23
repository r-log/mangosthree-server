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

/// Tests of the leaves of the warlock's everlasting affliction (affliction/EverlastingAffliction.cpp).

#include "support/TestHarness.h"
#include "spells/hooks/AfterHitHook.h"
#include "spells/hooks/DummyEffectHook.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/hooks/PeriodicTickHook.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/auras/SpellAuras.h"
#include "entities/creature/Creature.h"
#include "data/dbc/DBCStructure.h"
#include "support/SpellHandlerGolden.h"
#include "entities/player/Player.h"
#include "session/WorldSession.h"
#include "spells/SpellCooldownMgr.h"
#include "Utilities/ObjectGuid.h"
#include "spells/classes/warlock/affliction/DrainSoul.h"
#include "ai/CreatureAI.h"
#include "spells/classes/warlock/affliction/EverlastingAffliction.h"
#include "spells/classes/warlock/affliction/Pandemic.h"
#include "spells/handlers/SpellEffectScriptHandlers.h"
#include "game/spells/classes/warlock/WarlockTestHelpers.h"

#include <cstddef>
#include <string>
#include <utility>

using namespace WarlockTests;

namespace
{
    uint32 const EVERLASTING_REFRESH = 47422;

    uint32 const PANDEMIC_REFRESH = 92931;

    // A holder of the Everlasting Affliction rank `spellId` that `unit` holds on itself, put in its map.
    SpellAuraHolder* HoldRank(BareCreature& unit, uint32 spellId)
    {
        SpellAuraHolder* holder = new SpellAuraHolder(sSpellStore.LookupEntry(spellId), &unit, &unit, NULL, NULL);
        unit.HoldAura(spellId, *holder);
        return holder;
    }
}

TEST(WarlockRefreshes_TheFilesHoldTheirTwoRowsInTheGameAndTheLegacyTableNoLonger)
{
    // Everlasting Affliction's dummy-effect row of 47422 and Pandemic's of 92931; no default.
    SpellHandlerRegistry registry;
    CHECK_EQ(Warlock::RegisterEverlastingAffliction(registry), uint32(1));
    CHECK_EQ(Warlock::RegisterPandemic(registry), uint32(1));
    CHECK_EQ(registry.Count(), std::size_t(2));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(DummyEffectHook::Key), std::size_t(2));

    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(registry.Find<DummyEffectHook>(EVERLASTING_REFRESH) != NULL);
    CHECK(game.Find<DummyEffectHook>(EVERLASTING_REFRESH) == registry.Find<DummyEffectHook>(EVERLASTING_REFRESH));
    CHECK(registry.Find<DummyEffectHook>(PANDEMIC_REFRESH) != NULL);
    CHECK(game.Find<DummyEffectHook>(PANDEMIC_REFRESH) == registry.Find<DummyEffectHook>(PANDEMIC_REFRESH));

    // The two keys are lines of the golden.
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(DummyEffectHook::Key), EVERLASTING_REFRESH)));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(DummyEffectHook::Key), PANDEMIC_REFRESH)));

    // The legacy table of the warlock's script effects is gone altogether (WL28) with its row of 47422; no other hook
    // holds either id.
    CHECK(game.Find<PeriodicTickHook>(EVERLASTING_REFRESH) == NULL);
    CHECK(game.Find<AfterHitHook>(PANDEMIC_REFRESH) == NULL);

    // The talents' own spells hold no row: the world's proc row and the script's cast do their work.
    for (uint32 spellId : { EVERLASTING_RANK_1, EVERLASTING_RANK_2, EVERLASTING_RANK_3, PANDEMIC_RANK_1, PANDEMIC_RANK_2 })
    {
        CHECK(game.Find<DummyEffectHook>(spellId) == NULL);
        CHECK(game.Find<OnProcHook>(spellId) == NULL);
    }

    // Drain Soul keeps its two rows: the aura-remove row and the periodic-tick row.
    SpellHandlerRegistry drain;
    CHECK_EQ(Warlock::RegisterDrainSoul(drain), uint32(2));
    CHECK(drain.Find<PeriodicTickHook>(DRAIN_SOUL) != NULL);
    CHECK(game.Find<PeriodicTickHook>(DRAIN_SOUL) == drain.Find<PeriodicTickHook>(DRAIN_SOUL));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(PeriodicTickHook::Key), DRAIN_SOUL)));
}

TEST(WarlockRefreshes_TheLegacyEffectScriptFileNoLongerNamesTheRefresh)
{
    // The engine's table of script effects held the refresh as a label and a body that refreshed every holder of the
    // warlock whose mask named Corruption by its maximum: neither is in the file.
    std::string const text = GameFile("spells/handlers", "SpellEffectScriptHandlers.cpp");
    CHECK(!text.empty());
    CHECK(text.find("47422") == std::string::npos);
    CHECK(text.find("Everlasting") == std::string::npos);
}

TEST(WarlockRefreshes_EverlastingAfflictionsChanceIsTheRanksProcChanceInTheClientsData)
{
    // 47201 to 47203 hold a proc chance of 33, 66 and 100: the chance of a Drain Soul tick refreshing his Corruption.
    StoreRefreshTalents();
    CHECK_EQ(Warlock::EverlastingChance(1), int32(33));
    CHECK_EQ(Warlock::EverlastingChance(2), int32(66));
    CHECK_EQ(Warlock::EverlastingChance(3), int32(100));

    // No rank, a rank above the third: none.
    CHECK_EQ(Warlock::EverlastingChance(0), int32(0));
    CHECK_EQ(Warlock::EverlastingChance(4), int32(0));
    CHECK_EQ(Warlock::EverlastingChance(0xFFFFFFFFu), int32(0));
}

TEST(WarlockRefreshes_EverlastingAfflictionsRankIsTheHighestPassiveAuraTheWarlockHolds)
{
    StoreRefreshTalents();

    // None: rank 0, so a chance of 0.
    BareCreature none;
    CHECK_EQ(Warlock::EverlastingRank(none), uint32(0));
    CHECK_EQ(Warlock::EverlastingChance(Warlock::EverlastingRank(none)), int32(0));

    // Each rank alone.
    BareCreature first;
    SpellAuraHolder* one = HoldRank(first, EVERLASTING_RANK_1);
    CHECK_EQ(Warlock::EverlastingRank(first), uint32(1));
    CHECK_EQ(Warlock::EverlastingChance(Warlock::EverlastingRank(first)), int32(33));
    BareCreature second;
    SpellAuraHolder* two = HoldRank(second, EVERLASTING_RANK_2);
    CHECK_EQ(Warlock::EverlastingRank(second), uint32(2));
    CHECK_EQ(Warlock::EverlastingChance(Warlock::EverlastingRank(second)), int32(66));

    // Two at once, as a talent that is learned over a lower rank may leave them for an instant: the higher.
    BareCreature both;
    SpellAuraHolder* lower = HoldRank(both, EVERLASTING_RANK_1);
    SpellAuraHolder* top = HoldRank(both, EVERLASTING_RANK_3);
    CHECK_EQ(Warlock::EverlastingRank(both), uint32(3));
    CHECK_EQ(Warlock::EverlastingChance(Warlock::EverlastingRank(both)), int32(100));

    delete one;
    delete two;
    delete lower;
    delete top;
}

TEST(WarlockRefreshes_ARefreshRollsNeverAtZeroAndAlwaysAtAHundredWithNoDraw)
{
    // 33, 66 and 100 for Everlasting Affliction, 50 and 100 for Pandemic: the ends are certain, the rest a draw the
    // test does not judge.
    CHECK(!Warlock::RefreshRolls(0));
    CHECK(!Warlock::RefreshRolls(-1));
    CHECK(!Warlock::RefreshRolls(-100));
    CHECK(Warlock::RefreshRolls(100));
    CHECK(Warlock::RefreshRolls(101));
    CHECK(Warlock::RefreshRolls(0x7FFFFFFF));
    for (int32 i = 0; i < 100; ++i)
    {
        CHECK(Warlock::RefreshRolls(100));
        CHECK(!Warlock::RefreshRolls(0));
    }
}

TEST(WarlockRefreshes_ADrainSoulTickLetsTheRefreshesRollWhenItDealsDamageForACasterThatIsFound)
{
    CHECK(Warlock::DrainSoulTickRefreshes(1, true));
    CHECK(Warlock::DrainSoulTickRefreshes(5000, true));
    CHECK(!Warlock::DrainSoulTickRefreshes(0, true));
    CHECK(!Warlock::DrainSoulTickRefreshes(1, false));
    CHECK(!Warlock::DrainSoulTickRefreshes(0, false));
}

TEST(WarlockRefreshes_TheTwoScriptEffectsEndTheirEffectAndTouchNothingWithoutTheWarlocksDot)
{
    // 47422 and 92931 at effect 0: Return() with no target, and with a target that holds none of the warlock's
    // Corruption or Unstable Affliction. Any other effect index continues.
    SpellRowStorage rowEverlasting;
    SpellRowStorage rowPandemic;
    SpellEntry const& everlasting = SpellRow(rowEverlasting, EVERLASTING_REFRESH);
    SpellEntry const& pandemic = SpellRow(rowPandemic, PANDEMIC_REFRESH);
    BareCreature warlock;
    BareCreature target;
    int32 value = 1;
    int32 word = 0;

    DummyEffectContext noTarget(warlock, NULL, NULL, NULL, everlasting, EFFECT_INDEX_0, value, ObjectGuid(), NULL, word);
    CHECK(SpellHandlerRegistry::Game().Dispatch<DummyEffectHook>(EVERLASTING_REFRESH, noTarget).IsReturn());
    DummyEffectContext bare(warlock, &target, NULL, NULL, everlasting, EFFECT_INDEX_0, value, ObjectGuid(), &target, word);
    CHECK(SpellHandlerRegistry::Game().Dispatch<DummyEffectHook>(EVERLASTING_REFRESH, bare).IsReturn());
    DummyEffectContext second(warlock, &target, NULL, NULL, everlasting, EFFECT_INDEX_1, value, ObjectGuid(), &target, word);
    CHECK(SpellHandlerRegistry::Game().Dispatch<DummyEffectHook>(EVERLASTING_REFRESH, second).IsContinue());

    DummyEffectContext pNoTarget(warlock, NULL, NULL, NULL, pandemic, EFFECT_INDEX_0, value, ObjectGuid(), NULL, word);
    CHECK(SpellHandlerRegistry::Game().Dispatch<DummyEffectHook>(PANDEMIC_REFRESH, pNoTarget).IsReturn());
    DummyEffectContext pBare(warlock, &target, NULL, NULL, pandemic, EFFECT_INDEX_0, value, ObjectGuid(), &target, word);
    CHECK(SpellHandlerRegistry::Game().Dispatch<DummyEffectHook>(PANDEMIC_REFRESH, pBare).IsReturn());
    DummyEffectContext pSecond(warlock, &target, NULL, NULL, pandemic, EFFECT_INDEX_2, value, ObjectGuid(), &target, word);
    CHECK(SpellHandlerRegistry::Game().Dispatch<DummyEffectHook>(PANDEMIC_REFRESH, pSecond).IsContinue());

    // Neither effect changed the value the engine holds, and the target holds nothing of the warlock's.
    CHECK_EQ(value, int32(1));
    CHECK(target.Auras().GetSpellAuraHolder(CORRUPTION, warlock.GetObjectGuid()) == NULL);
    CHECK(target.Auras().GetSpellAuraHolder(30108, warlock.GetObjectGuid()) == NULL);
}
