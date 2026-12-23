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

/// Tests of spells/classes/paladin/retribution/DivineStorm.cpp: the five rows it registers (the pre-hit, after-hit and
/// after-cast rows of Divine Storm 53385, the target-selection and dummy-effect rows of its heal trigger 54171), in the
/// game's table and the golden too; the energize gate (3 and 4 enemies); the heal one enemy's hit sends and each
/// member's share of it (1, 2 and 3 members); and what each body does on a bare caster outside any cast (the energize
/// taken off the caster's own hit alone, the outcome each row answers for a hit that dealt and lost nothing, a heal or
/// the caster's own hit, the target row's empty list and its word, the dummy row's refusals). The Holy Power at 3 and 4
/// enemies, the heal on each of the three most injured members and the Hand of Light hits, as many as the enemies
/// damaged, are scenario 2075's.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "spells/classes/paladin/retribution/DivineStorm.h"
#include "game/spells/classes/paladin/PaladinTestHelpers.h"
#include "spells/hooks/AfterCastHook.h"
#include "spells/hooks/AfterHitHook.h"
#include "spells/hooks/DummyEffectHook.h"
#include "spells/hooks/PreHitHook.h"
#include "spells/hooks/SelectTargetsHook.h"

#include <cstddef>
#include <list>
#include <limits>
#include <utility>

using namespace PaladinTests;

namespace
{
    // Divine Storm, the trigger of its heal and the heal (Spell.dbc).
    uint32 const kDivineStorm = 53385;
    uint32 const kDivineStormHeals = 54171;
    uint32 const kDivineStormHeal = 54172;

    // Whether Divine Storm's pre-hit row leaves effect `eff` on the hit of `hit` by `paladin`, whose effect mask holds
    // all three effects before the row.
    bool KeepsTheEffect(SpellHandlerRegistry& registry, Unit& paladin, Unit& hit, SpellEffectIndex eff)
    {
        SpellRowStorage storage;
        SpellEntry const& storm = SpellRow(storage, kDivineStorm);
        uint32 effects = (1u << EFFECT_INDEX_0) | (1u << EFFECT_INDEX_1) | (1u << EFFECT_INDEX_2);
        PreHitContext ctx(paladin, hit, storm, NULL, &effects);
        CHECK(registry.Dispatch<PreHitHook>(kDivineStorm, ctx).IsContinue());
        return (effects & (1u << eff)) != 0;
    }

    // Whether the after-cast row, run for a cast that landed on `enemies` enemies, goes on to the engine (below 4
    // enemies it reads nothing of the caster, so a bare one is safe).
    bool RowGoesOn(SpellHandlerRegistry& registry, Unit& paladin, uint32 enemies)
    {
        SpellRowStorage storage;
        SpellEntry const& storm = SpellRow(storage, kDivineStorm);
        AfterCastContext ctx(paladin, storm, enemies, NULL, false, 0.0f, 0.0f, 0.0f, 0);
        return registry.Dispatch<AfterCastHook>(kDivineStorm, ctx).IsContinue();
    }
}

TEST(PaladinDivineStorm_TheFileHoldsItsFiveRowsInTheGameAndTheGolden)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Paladin::RegisterDivineStorm(registry), uint32(5));
    CHECK_EQ(registry.Count(), std::size_t(5));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(PreHitHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(AfterCastHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(AfterHitHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(SelectTargetsHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(DummyEffectHook::Key), std::size_t(1));

    CHECK(registry.Find<PreHitHook>(kDivineStorm) != NULL);
    CHECK(registry.Find<AfterCastHook>(kDivineStorm) != NULL);
    CHECK(registry.Find<AfterHitHook>(kDivineStorm) != NULL);
    CHECK(registry.Find<SelectTargetsHook>(kDivineStormHeals) != NULL);
    CHECK(registry.Find<DummyEffectHook>(kDivineStormHeals) != NULL);

    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(game.Find<PreHitHook>(kDivineStorm) == registry.Find<PreHitHook>(kDivineStorm));
    CHECK(game.Find<AfterCastHook>(kDivineStorm) == registry.Find<AfterCastHook>(kDivineStorm));
    CHECK(game.Find<AfterHitHook>(kDivineStorm) == registry.Find<AfterHitHook>(kDivineStorm));
    CHECK(game.Find<SelectTargetsHook>(kDivineStormHeals) == registry.Find<SelectTargetsHook>(kDivineStormHeals));
    CHECK(game.Find<DummyEffectHook>(kDivineStormHeals) == registry.Find<DummyEffectHook>(kDivineStormHeals));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(PreHitHook::Key), kDivineStorm)));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AfterCastHook::Key), kDivineStorm)));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AfterHitHook::Key), kDivineStorm)));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(SelectTargetsHook::Key), kDivineStormHeals)));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(DummyEffectHook::Key), kDivineStormHeals)));

    // The spell holds no target or dummy row, its trigger no hit or cast row, and the heal none at all.
    CHECK(registry.Find<DummyEffectHook>(kDivineStorm) == NULL);
    CHECK(registry.Find<SelectTargetsHook>(kDivineStorm) == NULL);
    CHECK(registry.Find<AfterHitHook>(kDivineStormHeals) == NULL);
    CHECK(registry.Find<AfterCastHook>(kDivineStormHeals) == NULL);
    CHECK(registry.Find<PreHitHook>(kDivineStormHeal) == NULL);
    CHECK(registry.Find<AfterHitHook>(kDivineStormHeal) == NULL);
    CHECK(registry.Find<DummyEffectHook>(kDivineStormHeal) == NULL);
}

TEST(PaladinDivineStorm_TheChargeOfHolyPowerComesOnFourOrMoreEnemies)
{
    for (uint32 enemies : { 0u, 1u, 2u, 3u })
    {
        CHECK(!Paladin::DivineStormGivesHolyPower(enemies));
    }
    for (uint32 enemies : { 4u, 5u, 8u, 255u })
    {
        CHECK(Paladin::DivineStormGivesHolyPower(enemies));
    }
}

TEST(PaladinDivineStorm_TheAfterCastRowGoesOnAtZeroToThreeEnemies)
{
    SpellHandlerRegistry registry;
    Paladin::RegisterDivineStorm(registry);
    BareCreature paladin;
    paladin.Be(50249, 2);

    // At 0 to 3 enemies the row goes on at once (a bare caster has no points to read before the gate, so a row that
    // read them would stop the run). The row goes on at every count, so whether it gives a charge is the gate's test
    // (DivineStormGivesHolyPower) and scenario 2075's: the energize needs a caster in a world.
    for (uint32 enemies : { 0u, 1u, 2u, 3u })
    {
        CHECK(RowGoesOn(registry, paladin, enemies));
    }
}

TEST(PaladinDivineStorm_TheHealOfOneHitIsTheTextsPercentOfTheWholeHitCutToAPoint)
{
    // 25 percent of 10000 is 2500; of 10003 it is 2500.75, 2500: the engine cuts, it does not round.
    CHECK_EQ(Paladin::DivineStormHeal(10000, 0, 25), 2500);
    CHECK_EQ(Paladin::DivineStormHeal(10003, 0, 25), 2500);
    CHECK_EQ(Paladin::DivineStormHeal(10003, 0, 100), 10003);

    // The part an absorb took counts as dealt: 700 dealt and 300 absorbed is a hit of 1000.
    CHECK_EQ(Paladin::DivineStormHeal(700, 300, 25), 250);
    CHECK_EQ(Paladin::DivineStormHeal(0, 15614, 25), 3903);

    // A hit that dealt and lost nothing and a percent of 0 or less send none.
    CHECK_EQ(Paladin::DivineStormHeal(0, 0, 25), 0);
    CHECK_EQ(Paladin::DivineStormHeal(10000, 0, 0), 0);
    CHECK_EQ(Paladin::DivineStormHeal(10000, 0, -25), 0);

    // A part of a point is none, and a sum beyond the base points' range is held to the largest.
    CHECK_EQ(Paladin::DivineStormHeal(3, 0, 25), 0);
    CHECK_EQ(Paladin::DivineStormHeal(4, 0, 25), 1);
    CHECK_EQ(Paladin::DivineStormHeal(4000000000u, 4000000000u, 100), std::numeric_limits<int32>::max());
}

TEST(PaladinDivineStorm_EachOfOneToThreeMembersReceivesTheHealDividedAndNothingForNoHeal)
{
    // 2500 for one enemy's hit: the member alone has it whole, two have 1250, three 833 (2499 in all: the parts of a
    // heal that does not divide come to less than it by up to the count less one).
    CHECK_EQ(Paladin::DivineStormShare(2500, 1), 2500);
    CHECK_EQ(Paladin::DivineStormShare(2500, 2), 1250);
    CHECK_EQ(Paladin::DivineStormShare(2500, 3), 833);
    CHECK_EQ(3 * Paladin::DivineStormShare(2500, 3), 2499);

    // No member counted (a word read outside a cast) takes the whole, as one does.
    CHECK_EQ(Paladin::DivineStormShare(2500, 0), 2500);
    CHECK_EQ(Paladin::DivineStormShare(2500, -1), 2500);

    // A heal of 0 or less and a share below a point send nothing.
    CHECK_EQ(Paladin::DivineStormShare(0, 3), 0);
    CHECK_EQ(Paladin::DivineStormShare(-6, 3), 0);
    CHECK_EQ(Paladin::DivineStormShare(2, 3), 0);
}

TEST(PaladinDivineStorm_ThePreHitRowTakesTheEnergizeOffTheCastersOwnHitAndNothingOffAnEnemys)
{
    SpellHandlerRegistry registry;
    Paladin::RegisterDivineStorm(registry);
    BareCreature paladin;
    paladin.Be(50249, 2);
    BareCreature enemy;
    enemy.Be(50249, 3);

    // The caster's own hit: the energize (effect 0) goes, the dummy (effect 1) and the weapon effect (effect 2) stay.
    CHECK(!KeepsTheEffect(registry, paladin, paladin, EFFECT_INDEX_0));
    CHECK(KeepsTheEffect(registry, paladin, paladin, EFFECT_INDEX_1));
    CHECK(KeepsTheEffect(registry, paladin, paladin, EFFECT_INDEX_2));

    // An enemy's hit keeps every effect it was given.
    CHECK(KeepsTheEffect(registry, paladin, enemy, EFFECT_INDEX_0));
    CHECK(KeepsTheEffect(registry, paladin, enemy, EFFECT_INDEX_1));
    CHECK(KeepsTheEffect(registry, paladin, enemy, EFFECT_INDEX_2));
}

TEST(PaladinDivineStorm_TheAfterHitRowGoesOnForAHealTheCastersOwnHitOrAHitThatDealtAndLostNothing)
{
    SpellHandlerRegistry registry;
    Paladin::RegisterDivineStorm(registry);
    BareCreature paladin;
    paladin.Be(50249, 2);
    BareCreature enemy;
    enemy.Be(50249, 3);
    SpellRowStorage storage;
    SpellEntry const& storm = SpellRow(storage, kDivineStorm);

    // A hit that dealt nothing and lost nothing (the row goes on on every path, so the cast itself is scenario
    // 2075's).
    {
        AfterHitContext ctx(paladin, enemy, storm, 0, false, 0, 0, false);
        CHECK(registry.Dispatch<AfterHitHook>(kDivineStorm, ctx).IsContinue());
    }
    // A heal, and the caster's own hit, whatever the amount.
    {
        AfterHitContext ctx(paladin, enemy, storm, 5000, false, 0, 0, true);
        CHECK(registry.Dispatch<AfterHitHook>(kDivineStorm, ctx).IsContinue());
    }
    {
        AfterHitContext ctx(paladin, paladin, storm, 5000, false, 0, 0, false);
        CHECK(registry.Dispatch<AfterHitHook>(kDivineStorm, ctx).IsContinue());
    }
}

TEST(PaladinDivineStorm_TheTargetRowKeepsTheEnginesPickAndWritesItsCountAsTheWord)
{
    SpellHandlerRegistry registry;
    Paladin::RegisterDivineStorm(registry);
    BareCreature paladin;
    paladin.Be(50249, 2);
    BareCreature member;
    member.Be(50249, 3);
    SpellRowStorage storage;
    SpellEntry const& heals = SpellRow(storage, kDivineStormHeals);

    // A cast's own context picks the three most injured of the raid or party; one built outside a cast leaves the
    // list empty (the engine's pick has no cast to fill from), and its count, 0, is the word.
    int32 word = 99;
    uint32 maxTargets = 0;
    {
        std::list<Unit*> targets = { &paladin, &member };
        SelectTargetsContext ctx(paladin, heals, EFFECT_INDEX_0, TARGET_ALL_RAID_AROUND_CASTER, targets, maxTargets,
                                 NULL, NULL, 100.0f, &word);
        CHECK(registry.Dispatch<SelectTargetsHook>(kDivineStormHeals, ctx).IsContinue());
        CHECK(targets.empty());
        CHECK_EQ(word, 0);
        CHECK_EQ(maxTargets, uint32(0));
    }

    // The spell holds one effect: any other index leaves the list and the word as they were.
    word = 99;
    {
        std::list<Unit*> targets = { &paladin, &member };
        SelectTargetsContext ctx(paladin, heals, EFFECT_INDEX_1, TARGET_ALL_RAID_AROUND_CASTER, targets, maxTargets,
                                 NULL, NULL, 100.0f, &word);
        CHECK(registry.Dispatch<SelectTargetsHook>(kDivineStormHeals, ctx).IsContinue());
        CHECK_EQ(targets.size(), std::size_t(2));
        CHECK_EQ(word, 99);
    }
}

TEST(PaladinDivineStorm_TheDummyRowAnswersItsEffectHandledWithNoMemberOrNoShare)
{
    SpellHandlerRegistry registry;
    Paladin::RegisterDivineStorm(registry);
    BareCreature paladin;
    paladin.Be(50249, 2);
    BareCreature member;
    member.Be(50249, 3);
    SpellRowStorage storage;
    SpellEntry const& heals = SpellRow(storage, kDivineStormHeals);
    int32 word = 3;

    // The effect is the whole of the spell: the row answers it handled, with no member to heal and with a share of
    // nothing (a heal of 2 divided among 3 members, and a heal of 0); the row answers handled on every path, so
    // whether it casts is scenario 2075's.
    {
        int32 value = 2500;
        DummyEffectContext ctx(paladin, NULL, NULL, NULL, heals, EFFECT_INDEX_0, value, ObjectGuid(), NULL, word);
        CHECK(registry.Dispatch<DummyEffectHook>(kDivineStormHeals, ctx).IsReturn());
    }
    {
        int32 value = 2;
        DummyEffectContext ctx(paladin, &member, NULL, NULL, heals, EFFECT_INDEX_0, value, ObjectGuid(), NULL, word);
        CHECK(registry.Dispatch<DummyEffectHook>(kDivineStormHeals, ctx).IsReturn());
    }
    {
        int32 value = 0;
        DummyEffectContext ctx(paladin, &member, NULL, NULL, heals, EFFECT_INDEX_0, value, ObjectGuid(), NULL, word);
        CHECK(registry.Dispatch<DummyEffectHook>(kDivineStormHeals, ctx).IsReturn());
    }

    // Any other effect goes on to the engine.
    {
        int32 value = 2500;
        DummyEffectContext ctx(paladin, &member, NULL, NULL, heals, EFFECT_INDEX_1, value, ObjectGuid(), NULL, word);
        CHECK(registry.Dispatch<DummyEffectHook>(kDivineStormHeals, ctx).IsContinue());
    }
}
