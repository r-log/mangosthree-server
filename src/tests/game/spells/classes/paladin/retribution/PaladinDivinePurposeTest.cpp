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

/// Tests of Divine Purpose (Paladin::RollDivinePurpose and SpendDivinePurpose in spells/classes/paladin/Paladin.cpp,
/// the rows of the seven attacks and the three spenders): the rows each of the eight keys holds, in the game's table
/// and the golden, and the two new files' (Hammer of Wrath's one row, Inquisition's two); the rank the caster holds
/// (the higher first); the roll's gate (an attack that hit no enemy takes none, Inquisition's self cast always takes
/// it); what the roll and the spend do for a caster who holds neither rank or no aura; and that Zealotry, the aura and
/// the talent's ranks hold no row, so Zealotry never uses the aura up and no proc table rolls it. The roll's chance (7
/// and 15 percent, read from the rank's holder), the aura on the caster after each of the seven attacks, the spend by
/// each spender and the aura beside an aura of its icon are scenario 2083's: a cast needs a map. Also here, beside the
/// spend's launch context: the target it holds, and its cast by a held aura, which casts nothing without one.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "spells/classes/paladin/retribution/HammerOfWrath.h"
#include "spells/classes/paladin/retribution/Inquisition.h"
#include "game/spells/classes/paladin/PaladinTestHelpers.h"
#include "spells/hooks/AfterCastHook.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/LaunchHook.h"
#include "spells/hooks/OnProcHook.h"

#include <cstddef>
#include <utility>

using namespace PaladinTests;

namespace
{
    // The talent's two ranks and the spells that carry the rolls and the spends (Spell.dbc).
    uint32 const kRankOne = 85117;
    uint32 const kRankTwo = 86172;
    uint32 const kHammerOfWrath = 24275;
    uint32 const kExorcism = 879;
    uint32 const kHolyWrath = 2812;
    uint32 const kTemplarsVerdict = 85256;
    uint32 const kInquisition = 84963;
    uint32 const kWordOfGlory = 85673;

    // Puts a holder of `spellId` that holds nothing in `unit`'s holder map, the way an aura he holds stands there. Its
    // effects are empty, so it reads an amount of 0.
    void HoldAura(Unit& unit, uint32 spellId, HolderStorage& storage)
    {
        unit.Auras().GetSpellAuraHolderMap().insert(std::make_pair(spellId, &EmptyHolder(storage)));
    }

    // Whether the game's table and the golden hold a row of `Hook` on `spellId`.
    template <typename Hook>
    bool HeldByTheGameAndTheGolden(uint32 spellId)
    {
        return SpellHandlerRegistry::Game().Find<Hook>(spellId) != NULL &&
               SpellHandlerGolden::Holds(std::make_pair(uint32(Hook::Key), spellId));
    }
}

TEST(PaladinDivinePurpose_TheEightRowsAreInTheGameAndTheGolden)
{
    // The cast-end rolls of the seven attacks: Judgement (the row of its file), Exorcism, Holy Wrath, Hammer of Wrath,
    // Templar's Verdict, Divine Storm and Inquisition
    for (uint32 spellId : { JUDGEMENT, kExorcism, kHolyWrath, kHammerOfWrath, kTemplarsVerdict, uint32(53385),
                            kInquisition })
    {
        CHECK(HeldByTheGameAndTheGolden<AfterCastHook>(spellId));
    }
    // The spends of the three spenders, at the launch
    for (uint32 spellId : { kTemplarsVerdict, kInquisition, kWordOfGlory })
    {
        CHECK(HeldByTheGameAndTheGolden<LaunchHook>(spellId));
    }
}

TEST(PaladinDivinePurpose_TheTwoNewFilesHoldTheirRows)
{
    {
        SpellHandlerRegistry registry;
        CHECK_EQ(Paladin::RegisterHammerOfWrath(registry), uint32(1));
        CHECK_EQ(registry.Count(), std::size_t(1));
        CHECK_EQ(registry.CountDefaults(), std::size_t(0));
        CHECK_EQ(registry.CountAt(AfterCastHook::Key), std::size_t(1));
        CHECK(registry.Find<AfterCastHook>(kHammerOfWrath) != NULL);
        CHECK(SpellHandlerRegistry::Game().Find<AfterCastHook>(kHammerOfWrath) ==
              registry.Find<AfterCastHook>(kHammerOfWrath));
        // no spend: Hammer of Wrath costs mana
        CHECK(registry.Find<LaunchHook>(kHammerOfWrath) == NULL);
    }
    {
        SpellHandlerRegistry registry;
        CHECK_EQ(Paladin::RegisterInquisition(registry), uint32(2));
        CHECK_EQ(registry.Count(), std::size_t(2));
        CHECK_EQ(registry.CountDefaults(), std::size_t(0));
        CHECK_EQ(registry.CountAt(LaunchHook::Key), std::size_t(1));
        CHECK_EQ(registry.CountAt(AfterCastHook::Key), std::size_t(1));
        CHECK(registry.Find<LaunchHook>(kInquisition) != NULL);
        CHECK(registry.Find<AfterCastHook>(kInquisition) != NULL);
        CHECK(SpellHandlerRegistry::Game().Find<LaunchHook>(kInquisition) == registry.Find<LaunchHook>(kInquisition));
        CHECK(SpellHandlerRegistry::Game().Find<AfterCastHook>(kInquisition) ==
              registry.Find<AfterCastHook>(kInquisition));
    }
}

TEST(PaladinDivinePurpose_ZealotryTheAuraAndTheRanksHoldNoRow)
{
    // Zealotry (85696) never uses Divine Purpose up: it holds no launch row, nor any other
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(game.Find<LaunchHook>(ZEALOTRY) == NULL);
    CHECK(game.Find<AfterCastHook>(ZEALOTRY) == NULL);
    CHECK(game.Find<CheckProcHook>(ZEALOTRY) == NULL);
    CHECK(game.Find<OnProcHook>(ZEALOTRY) == NULL);

    // The ranks carry no proc data and no proc row (the roll is each attack's cast-end row); the aura holds none.
    for (uint32 spellId : { kRankOne, kRankTwo, DIVINE_PURPOSE })
    {
        CHECK(game.Find<CheckProcHook>(spellId) == NULL);
        CHECK(game.Find<OnProcHook>(spellId) == NULL);
        CHECK(game.Find<LaunchHook>(spellId) == NULL);
        CHECK(game.Find<AfterCastHook>(spellId) == NULL);
    }

    // Holy Wrath, Exorcism and Hammer of Wrath are no spenders: no launch row
    for (uint32 spellId : { kHolyWrath, kExorcism, kHammerOfWrath, JUDGEMENT, uint32(53385) })
    {
        CHECK(game.Find<LaunchHook>(spellId) == NULL);
    }
}

TEST(PaladinDivinePurpose_TheConstantsAreTheClientsIds)
{
    CHECK_EQ(Paladin::DIVINE_PURPOSE_AURA, DIVINE_PURPOSE);
    CHECK_EQ(Paladin::DIVINE_PURPOSE_RANKS[0], kRankTwo);
    CHECK_EQ(Paladin::DIVINE_PURPOSE_RANKS[1], kRankOne);
}

TEST(PaladinDivinePurpose_TheRankIsTheHigherOneHeld)
{
    BareCreature paladin;
    paladin.Be(50249, 2);
    CHECK_EQ(Paladin::DivinePurposeRank(paladin), uint32(0));

    HolderStorage rankOneStorage;
    HoldAura(paladin, kRankOne, rankOneStorage);
    CHECK_EQ(Paladin::DivinePurposeRank(paladin), kRankOne);

    HolderStorage rankTwoStorage;
    HoldAura(paladin, kRankTwo, rankTwoStorage);
    CHECK_EQ(Paladin::DivinePurposeRank(paladin), kRankTwo);

    // rank 2 alone is rank 2
    BareCreature other;
    other.Be(50249, 3);
    HolderStorage onlyStorage;
    HoldAura(other, kRankTwo, onlyStorage);
    CHECK_EQ(Paladin::DivinePurposeRank(other), kRankTwo);

    // the aura the roll gives is no rank
    BareCreature holder;
    holder.Be(50249, 4);
    HolderStorage auraStorage;
    HoldAura(holder, DIVINE_PURPOSE, auraStorage);
    CHECK_EQ(Paladin::DivinePurposeRank(holder), uint32(0));
}

TEST(PaladinDivinePurpose_AnAttackThatHitNoEnemyRollsNoneAndInquisitionAlwaysRolls)
{
    // an attack that needs an enemy rolls when it hit one or more
    CHECK(!Paladin::DivinePurposeRolls(0, true));
    CHECK(Paladin::DivinePurposeRolls(1, true));
    CHECK(Paladin::DivinePurposeRolls(2, true));
    CHECK(Paladin::DivinePurposeRolls(40, true));

    // Inquisition aims at the caster: no enemy is hit and the roll is made
    CHECK(Paladin::DivinePurposeRolls(0, false));
    CHECK(Paladin::DivinePurposeRolls(1, false));
}

TEST(PaladinDivinePurpose_TheRollGivesNothingToACasterWithNoRankOrNoChance)
{
    BareCreature paladin;
    paladin.Be(50249, 2);
    BareCreature camel;
    camel.Be(50249, 3);
    SpellRowStorage storage;

    // no talent: nothing cast, whatever the cast hit
    for (uint32 enemies : { 0u, 1u, 3u })
    {
        for (bool needsEnemy : { true, false })
        {
            AfterCastContext ctx(paladin, SpellRow(storage, kTemplarsVerdict), enemies, &camel, false, 0.0f, 0.0f, 0.0f,
                                 0);
            Paladin::RollDivinePurpose(ctx, needsEnemy);
            CHECK(paladin.Auras().GetSpellAuraHolderMap().empty());
        }
    }

    // a rank whose holder carries no effect reads a chance of 0, which never lands and asks the seam of no source: the
    // caster's holders stay the rank's alone
    HolderStorage rankStorage;
    HoldAura(paladin, kRankTwo, rankStorage);
    for (uint32 enemies : { 0u, 1u })
    {
        AfterCastContext ctx(paladin, SpellRow(storage, kTemplarsVerdict), enemies, &camel, false, 0.0f, 0.0f, 0.0f, 0);
        Paladin::RollDivinePurpose(ctx, true);
        Paladin::RollDivinePurpose(ctx, false);
        CHECK_EQ(paladin.Auras().GetSpellAuraHolderMap().size(), std::size_t(1));
        CHECK(!paladin.Auras().HasAura(DIVINE_PURPOSE));
    }
}

TEST(PaladinDivinePurpose_TheLaunchContextHoldsTheCastsTargetAndCastsByAHeldAuraAlone)
{
    BareCreature paladin;
    paladin.Be(50249, 2);
    BareCreature camel;
    camel.Be(50249, 3);
    SpellRowStorage storage;
    SpellEntry const& spell = SpellRow(storage, kTemplarsVerdict);

    LaunchContext untargeted(paladin, spell, 0);
    CHECK(untargeted.target == NULL);
    LaunchContext ctx(paladin, spell, 0, &camel);
    CHECK(ctx.target == &camel);

    // no aura of that spell, or a holder with no effect at the index asked: nothing is cast
    CHECK(!ctx.CastTriggeredByAura(camel, kExorcism, kRankOne, EFFECT_INDEX_0));
    HolderStorage rankStorage;
    HoldAura(paladin, kRankOne, rankStorage);
    int32 const points[MAX_EFFECT_INDEX] = { 30, 0, 0 };
    CHECK(!ctx.CastTriggeredByAura(camel, kExorcism, kRankOne, EFFECT_INDEX_0, points));
    CHECK(camel.Auras().GetSpellAuraHolderMap().empty());
    CHECK_EQ(paladin.Auras().GetSpellAuraHolderMap().size(), std::size_t(1));
}

TEST(PaladinDivinePurpose_TheSpendOfACasterWithNoAuraChangesNothing)
{
    BareCreature paladin;
    paladin.Be(50249, 2);
    SpellRowStorage storage;
    LaunchContext ctx(paladin, SpellRow(storage, kTemplarsVerdict), 0);
    Paladin::SpendDivinePurpose(ctx);
    CHECK(paladin.Auras().GetSpellAuraHolderMap().empty());

    // the talent's rank is no aura to spend: it stays
    HolderStorage rankStorage;
    HoldAura(paladin, kRankOne, rankStorage);
    LaunchContext again(paladin, SpellRow(storage, kInquisition), 0);
    Paladin::SpendDivinePurpose(again);
    CHECK(paladin.Auras().HasAura(kRankOne));
    CHECK_EQ(paladin.Auras().GetSpellAuraHolderMap().size(), std::size_t(1));
}
