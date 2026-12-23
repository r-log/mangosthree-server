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

/// Tests of the leaves of the warlock's life tap (affliction/LifeTap.cpp).

#include "support/TestHarness.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/DummyEffectHook.h"
#include "spells/hooks/PeriodicTickHook.h"
#include "spells/hooks/SelectTargetsHook.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/auras/SpellAuras.h"
#include "entities/creature/Creature.h"
#include "data/dbc/DBCStructure.h"
#include "entities/player/Player.h"
#include "session/WorldSession.h"
#include "spells/SpellCooldownMgr.h"
#include "Utilities/ObjectGuid.h"
#include "ai/CreatureAI.h"
#include "spells/classes/warlock/affliction/BaneOfDoom.h"
#include "spells/classes/warlock/affliction/CurseOfExhaustion.h"
#include "spells/classes/warlock/affliction/CurseOfTheElements.h"
#include "spells/classes/warlock/affliction/CurseOfTongues.h"
#include "spells/classes/warlock/affliction/LifeTap.h"
#include "spells/handlers/SpellEffectScriptHandlers.h"
#include "game/spells/classes/warlock/WarlockTestHelpers.h"

#include <cstddef>
#include <cstdint>

using namespace WarlockTests;

namespace
{
    uint32 const LIFE_TAP = 1454;

    uint32 const LIFE_TAP_ENERGIZE = 31818;

    uint32 const IMPROVED_LIFE_TAP_RANK_2 = 18183;

    uint32 const MANA_FEED_ENERGIZE = 32553;

    uint32 const GLYPH_OF_LIFE_TAP = 63320;
}

TEST(WarlockLifeTapCurses_TheFilesHoldTheirRowsInTheGame)
{
    // Life Tap: the dummy-effect row of 1454; Bane of Doom: the periodic-tick row of 603 and the select-targets row of
    // 18662; each curse: the aura-apply row of its spell. No default.
    SpellHandlerRegistry registry;
    CHECK_EQ(Warlock::RegisterLifeTap(registry), uint32(1));
    CHECK_EQ(Warlock::RegisterBaneOfDoom(registry), uint32(2));
    CHECK_EQ(Warlock::RegisterCurseOfTheElements(registry), uint32(1));
    CHECK_EQ(Warlock::RegisterCurseOfTongues(registry), uint32(1));
    CHECK_EQ(Warlock::RegisterCurseOfExhaustion(registry), uint32(1));
    CHECK_EQ(registry.Count(), std::size_t(6));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(DummyEffectHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(PeriodicTickHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(SelectTargetsHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(AuraApplyHook::Key), std::size_t(3));

    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(registry.Find<DummyEffectHook>(LIFE_TAP) != NULL);
    CHECK(game.Find<DummyEffectHook>(LIFE_TAP) == registry.Find<DummyEffectHook>(LIFE_TAP));
    CHECK(registry.Find<PeriodicTickHook>(BANE_OF_DOOM) != NULL);
    CHECK(game.Find<PeriodicTickHook>(BANE_OF_DOOM) == registry.Find<PeriodicTickHook>(BANE_OF_DOOM));
    CHECK(registry.Find<SelectTargetsHook>(EBON_IMP_SUMMON) != NULL);
    CHECK(game.Find<SelectTargetsHook>(EBON_IMP_SUMMON) == registry.Find<SelectTargetsHook>(EBON_IMP_SUMMON));
    for (CurseCut const& curse : CUTS)
    {
        CHECK(registry.Find<AuraApplyHook>(curse.spellId) != NULL);
        CHECK(game.Find<AuraApplyHook>(curse.spellId) == registry.Find<AuraApplyHook>(curse.spellId));
    }

    // The energize spell, the glyph (a global-cooldown modifier with no row), the other curse and the banes hold none
    // of these rows, but Bane of Havoc's apply row, which puts its tracker on the warlock (destruction/BaneOfHavoc.cpp).
    CHECK(game.Find<DummyEffectHook>(LIFE_TAP_ENERGIZE) == NULL);
    CHECK(game.Find<DummyEffectHook>(MANA_FEED_ENERGIZE) == NULL);
    CHECK(game.Find<DummyEffectHook>(GLYPH_OF_LIFE_TAP) == NULL);
    CHECK(game.Find<AuraApplyHook>(CURSE_OF_WEAKNESS) == NULL);
    CHECK(game.Find<AuraApplyHook>(BANE_OF_DOOM) == NULL);
    CHECK(game.Find<AuraApplyHook>(BANE_OF_AGONY) == NULL);
    CHECK(game.Find<AuraApplyHook>(BANE_OF_HAVOC) != NULL);
    CHECK(game.Find<PeriodicTickHook>(BANE_OF_HAVOC) == NULL);
    CHECK(game.Find<SelectTargetsHook>(BANE_OF_DOOM) == NULL);
}

TEST(WarlockLifeTapCurses_LifeTapCostsTheCostEffectsShareOfHisMaxHealthAndGivesTheManaEffectsShareOfIt)
{
    // The client's numbers, 15 of the maximum health and 120 of that: a maximum of 1000 costs 150 and gives 180.
    CHECK_EQ(Warlock::LifeTapCost(1000, 15), uint32(150));
    CHECK_EQ(Warlock::LifeTapMana(150, 120), int32(180));
    CHECK_EQ(Warlock::LifeTapCost(100000, 15), uint32(15000));
    CHECK_EQ(Warlock::LifeTapMana(15000, 120), int32(18000));

    // Improved Life Tap's ranks add 10 and 20 to the 120: 130 and 140 of the cost.
    CHECK_EQ(Warlock::LifeTapMana(15000, 130), int32(19500));
    CHECK_EQ(Warlock::LifeTapMana(15000, 140), int32(21000));

    // The fraction is cut off at each step: 1005 x 15 / 100 is 150, and 151 x 120 / 100 is 181.
    CHECK_EQ(Warlock::LifeTapCost(1005, 15), uint32(150));
    CHECK_EQ(Warlock::LifeTapMana(151, 120), int32(181));
    CHECK_EQ(Warlock::LifeTapCost(6, 15), uint32(0));
    CHECK_EQ(Warlock::LifeTapMana(0, 120), int32(0));

    // A percent of 0 or less costs and gives nothing.
    CHECK_EQ(Warlock::LifeTapCost(1000, 0), uint32(0));
    CHECK_EQ(Warlock::LifeTapCost(1000, -15), uint32(0));
    CHECK_EQ(Warlock::LifeTapMana(150, 0), int32(0));
    CHECK_EQ(Warlock::LifeTapMana(150, -120), int32(0));

    // The largest numbers wrap nowhere: the cost of a maximum of 2^32 - 1 is 644245094, and the mana is held to the
    // largest value of the energize's base points.
    CHECK_EQ(Warlock::LifeTapCost(UINT32_MAX, 15), uint32(644245094));
    CHECK_EQ(Warlock::LifeTapMana(UINT32_MAX, 120), int32(INT32_MAX));
}

TEST(WarlockLifeTapCurses_ImprovedLifeTapAddsItsAmountToTheManaShare)
{
    // The tooltip's $tap1 and $tap2 add the rank's 10 or 20 to the second effect's 120; no talent, or an amount of 0 or
    // less, leaves the 120.
    CHECK_EQ(Warlock::LifeTapManaPercent(120, 0), int32(120));
    CHECK_EQ(Warlock::LifeTapManaPercent(120, 10), int32(130));
    CHECK_EQ(Warlock::LifeTapManaPercent(120, 20), int32(140));
    CHECK_EQ(Warlock::LifeTapManaPercent(120, -10), int32(120));
}

TEST(WarlockLifeTapCurses_ManaFeedGivesTheDemonItsShareOfTheTapsMana)
{
    // The share of the mana the tap gave: 30 or 60 percent, the fraction cut off.
    CHECK_EQ(Warlock::ManaFeedShare(18000, 30), int32(5400));
    CHECK_EQ(Warlock::ManaFeedShare(21000, 60), int32(12600));
    CHECK_EQ(Warlock::ManaFeedShare(19500, 30), int32(5850));
    CHECK_EQ(Warlock::ManaFeedShare(3, 30), int32(0));

    // No talent, a percent or a mana of 0 or less: nothing.
    CHECK_EQ(Warlock::ManaFeedShare(21000, 0), int32(0));
    CHECK_EQ(Warlock::ManaFeedShare(21000, -30), int32(0));
    CHECK_EQ(Warlock::ManaFeedShare(0, 60), int32(0));
    CHECK_EQ(Warlock::ManaFeedShare(-5, 60), int32(0));

    // The largest mana wraps nowhere: 2147483647 x 60 / 100 is 1288490188, and a share over the largest value is held
    // to it.
    CHECK_EQ(Warlock::ManaFeedShare(INT32_MAX, 60), int32(1288490188));
    CHECK_EQ(Warlock::ManaFeedShare(INT32_MAX, 200), int32(INT32_MAX));
}

TEST(WarlockLifeTapCurses_LifeTapPaysOnlyFromAHealthAboveTheCost)
{
    CHECK(Warlock::LifeTapPays(151, 150));
    CHECK(!Warlock::LifeTapPays(150, 150));
    CHECK(!Warlock::LifeTapPays(149, 150));
    CHECK(!Warlock::LifeTapPays(0, 0));
    CHECK(Warlock::LifeTapPays(1, 0));
}

TEST(WarlockLifeTapCurses_LifeTapTakesTheCostFromHisHealthAndAnswersTheMana)
{
    BareCreature warlock;
    warlock.SetMaxHealth(1000);

    // At full health: 150 off his health, 180 of mana given; again, from 850: 700 left.
    warlock.SetHealth(1000);
    CHECK_EQ(Warlock::LifeTapPay(warlock, 15, 120), int32(180));
    CHECK_EQ(warlock.GetHealth(), uint32(850));
    CHECK_EQ(Warlock::LifeTapPay(warlock, 15, 120), int32(180));
    CHECK_EQ(warlock.GetHealth(), uint32(700));

    // A health one above the cost pays and is left at 1; a health at the cost pays nothing and keeps it.
    warlock.SetHealth(151);
    CHECK_EQ(Warlock::LifeTapPay(warlock, 15, 120), int32(180));
    CHECK_EQ(warlock.GetHealth(), uint32(1));
    warlock.SetHealth(150);
    CHECK_EQ(Warlock::LifeTapPay(warlock, 15, 120), int32(0));
    CHECK_EQ(warlock.GetHealth(), uint32(150));
    warlock.SetHealth(100);
    CHECK_EQ(Warlock::LifeTapPay(warlock, 15, 120), int32(0));
    CHECK_EQ(warlock.GetHealth(), uint32(100));

    // A cost that gives no mana pays nothing: a maximum of 6 costs 0, and a mana percent of 0 gives none.
    BareCreature frail;
    frail.SetMaxHealth(6);
    frail.SetHealth(6);
    CHECK_EQ(Warlock::LifeTapPay(frail, 15, 120), int32(0));
    CHECK_EQ(frail.GetHealth(), uint32(6));
    warlock.SetHealth(1000);
    CHECK_EQ(Warlock::LifeTapPay(warlock, 15, 0), int32(0));
    CHECK_EQ(Warlock::LifeTapPay(warlock, 0, 120), int32(0));
    CHECK_EQ(warlock.GetHealth(), uint32(1000));
}

TEST(WarlockLifeTapCurses_LifeTapsRowEndsTheFirstEffectAndPaysNothingFromAHealthTooLow)
{
    StoreTestEffects();
    SpellRowStorage storage;
    SpellEntry const& row = SpellRow(storage, TAP_ROW);
    BareCreature warlock;
    warlock.Be(2961, 600001);
    warlock.SetMaxHealth(1000);

    // 100 of 1000: under the cost of 150, so nothing comes off, no energize is cast, and the effect still ends.
    warlock.SetHealth(100);
    int32 value = 0;
    int32 word = 0;
    DummyEffectContext tooLow(warlock, &warlock, NULL, NULL, row, EFFECT_INDEX_0, value, ObjectGuid(), NULL, word);
    CHECK(SpellHandlerRegistry::Game().Dispatch<DummyEffectHook>(LIFE_TAP, tooLow).IsReturn());
    CHECK_EQ(warlock.GetHealth(), uint32(100));
    CHECK_EQ(value, int32(0));

    // The same with Improved Life Tap's second rank held: the share is bigger, the cost the same, so a health under it
    // pays nothing still.
    HolderStorage improvedStorage;
    SpellAuraHolder& improved = EmptyHolder(improvedStorage);
    warlock.HoldAura(IMPROVED_LIFE_TAP_RANK_2, improved);
    DummyEffectContext improvedTooLow(warlock, &warlock, NULL, NULL, row, EFFECT_INDEX_0, value, ObjectGuid(), NULL, word);
    CHECK(SpellHandlerRegistry::Game().Dispatch<DummyEffectHook>(LIFE_TAP, improvedTooLow).IsReturn());
    CHECK_EQ(warlock.GetHealth(), uint32(100));
    CHECK_EQ(value, int32(0));

    // A maximum health too low for the cost to give mana is no tap either.
    BareCreature frail;
    frail.Be(2961, 600002);
    frail.SetMaxHealth(6);
    frail.SetHealth(6);
    DummyEffectContext tiny(frail, &frail, NULL, NULL, row, EFFECT_INDEX_0, value, ObjectGuid(), NULL, word);
    CHECK(SpellHandlerRegistry::Game().Dispatch<DummyEffectHook>(LIFE_TAP, tiny).IsReturn());
    CHECK_EQ(frail.GetHealth(), uint32(6));

    // Another effect of the spell is not the tap: the effect goes on to the engine's, and nothing is paid.
    warlock.SetHealth(1000);
    DummyEffectContext other(warlock, &warlock, NULL, NULL, row, EFFECT_INDEX_1, value, ObjectGuid(), NULL, word);
    CHECK(SpellHandlerRegistry::Game().Dispatch<DummyEffectHook>(LIFE_TAP, other).IsContinue());
    CHECK_EQ(warlock.GetHealth(), uint32(1000));
}
