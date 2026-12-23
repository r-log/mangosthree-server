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

/// Tests of spells/classes/shaman/enhancement/UnleashElements.cpp: the one row it registers, in the game's table too, the
/// unleash spell of each imbue's enchantment, the friend-or-enemy split of the unleash spells, the spells a pair of hands
/// unleashes (one for each distinct imbue, the main hand first), and what the row does for a caster that is no player.
/// Scenario 1650 records each imbue's unleash, and both hands, in play.

#include "support/TestHarness.h"
#include "spells/classes/shaman/enhancement/UnleashElements.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/DummyEffectHook.h"
#include "spells/data/SpellMgr.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "game/spells/classes/shaman/ShamanTestHelpers.h"

#include <cstddef>

using namespace ShamanTests;

TEST(ShamanUnleashElements_TheFileHoldsItsThreeRowsInTheGameAndNoUnleashSpellHoldsADummyRow)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Shaman::RegisterUnleashElements(registry), uint32(3));
    CHECK_EQ(registry.Count(), std::size_t(3));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(DummyEffectHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(CheckProcHook::Key), std::size_t(2));
    CHECK(registry.Find<DummyEffectHook>(73680) != NULL);
    CHECK(registry.Find<CheckProcHook>(73683) != NULL);
    CHECK(registry.Find<CheckProcHook>(73685) != NULL);
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(game.Find<DummyEffectHook>(73680) == registry.Find<DummyEffectHook>(73680));
    CHECK(game.Find<CheckProcHook>(73683) == registry.Find<CheckProcHook>(73683));
    CHECK(game.Find<CheckProcHook>(73685) == registry.Find<CheckProcHook>(73685));
    for (uint32 spellId : { 73681u, 73682u, 73683u, 73684u, 73685u })
    {
        CHECK(registry.Find<DummyEffectHook>(spellId) == NULL);
    }
    // Unleash Wind, Frost and Earth hold no check-proc row.
    for (uint32 spellId : { 73681u, 73682u, 73684u })
    {
        CHECK(registry.Find<CheckProcHook>(spellId) == NULL);
    }
}

namespace
{
    /// What the check-proc row of `buff` (73683 or 73685), run for an event of `procSpell` (0 for none) whose procEx is
    /// `procEx`, answers: 1 for Return(true), 0 for Return(false), -1 for Continue.
    int UnleashCheckAnswer(SpellHandlerRegistry& registry, uint32 buff, uint32 procSpell, uint32 procEx)
    {
        BareCreature owner;
        owner.Be(50249, 3);
        SpellRowStorage auraStorage;
        SpellEntry const& aura = SpellRow(auraStorage, buff);
        SpellRowStorage eventStorage;
        SpellEntry const* event = procSpell ? &SpellRow(eventStorage, procSpell) : NULL;
        HolderStorage holderStorage;
        CheckProcContext ctx(owner, NULL, aura, AuraHandle(EmptyHolder(holderStorage)), event,
                             PROC_FLAG_SUCCESSFUL_NEGATIVE_SPELL_HIT, procEx, 0);
        SpellHandlerOutcome<bool> const outcome = registry.Dispatch<CheckProcHook>(buff, ctx);
        if (!outcome.IsReturn())
        {
            return -1;
        }
        return outcome.GetValue() ? 1 : 0;
    }
}

TEST(ShamanUnleashElements_AChargeIsSpentOnlyAtTheCastEndOfASpellOfItsList)
{
    // Unleash Flame: Flame Shock, Fire Nova's hit and Lava Burst.
    for (uint32 spellId : { 8050u, 8349u, 51505u })
    {
        CHECK(Shaman::UnleashFlameSpends(spellId, true));
        CHECK(!Shaman::UnleashFlameSpends(spellId, false));
    }
    // Any other spell, a heal, Earthquake (77478) and no spell spend none.
    for (uint32 spellId : { 8042u, 8056u, 403u, 421u, 331u, 77478u, 0u })
    {
        CHECK(!Shaman::UnleashFlameSpends(spellId, true));
    }
    // Unleash Life, at the hit: Healing Wave, Chain Heal, Healing Surge, Riptide and Greater Healing Wave.
    for (uint32 spellId : { 331u, 1064u, 8004u, 61295u, 77472u })
    {
        CHECK(Shaman::UnleashLifeSpends(spellId, true));
        CHECK(!Shaman::UnleashLifeSpends(spellId, false));
    }
    for (uint32 spellId : { 8050u, 51505u, 403u, 974u, 52127u, 77478u, 0u })
    {
        CHECK(!Shaman::UnleashLifeSpends(spellId, true));
    }
}

TEST(ShamanUnleashElements_TheRowsGoOnForTheSpendingEventOfTheirListAndRefuseEveryOtherEvent)
{
    SpellHandlerRegistry registry;
    Shaman::RegisterUnleashElements(registry);
    // Continue, never Return(true): the engine's own mask and cast-end rule still run.
    CHECK_EQ(UnleashCheckAnswer(registry, 73683, 8050, PROC_EX_CAST_END), -1);
    CHECK_EQ(UnleashCheckAnswer(registry, 73683, 8349, PROC_EX_CAST_END), -1);
    CHECK_EQ(UnleashCheckAnswer(registry, 73683, 51505, PROC_EX_CAST_END), -1);
    CHECK_EQ(UnleashCheckAnswer(registry, 73685, 331, PROC_EX_NORMAL_HIT), -1);
    CHECK_EQ(UnleashCheckAnswer(registry, 73685, 61295, PROC_EX_CRITICAL_HIT), -1);
    CHECK_EQ(UnleashCheckAnswer(registry, 73685, 77472, PROC_EX_NORMAL_HIT), -1);
    // The other event of a spell of the list (Flame's hit, Life's cast end), another spell, Earthquake and an event with no
    // spell are refused.
    CHECK_EQ(UnleashCheckAnswer(registry, 73683, 8050, PROC_EX_NORMAL_HIT), 0);
    CHECK_EQ(UnleashCheckAnswer(registry, 73683, 8042, PROC_EX_CAST_END), 0);
    CHECK_EQ(UnleashCheckAnswer(registry, 73683, 0, PROC_EX_CAST_END), 0);
    CHECK_EQ(UnleashCheckAnswer(registry, 73685, 8004, PROC_EX_CAST_END), 0);
    CHECK_EQ(UnleashCheckAnswer(registry, 73685, 77478, PROC_EX_NORMAL_HIT), 0);
    CHECK_EQ(UnleashCheckAnswer(registry, 73685, 8050, PROC_EX_NORMAL_HIT), 0);
}

TEST(ShamanUnleashElements_EachImbuesEnchantmentHasItsOwnUnleashSpell)
{
    CHECK_EQ(Shaman::UnleashSpellOf(283), uint32(73681));       // Windfury Weapon: Unleash Wind
    CHECK_EQ(Shaman::UnleashSpellOf(2), uint32(73682));         // Frostbrand Weapon: Unleash Frost
    CHECK_EQ(Shaman::UnleashSpellOf(5), uint32(73683));         // Flametongue Weapon: Unleash Flame
    CHECK_EQ(Shaman::UnleashSpellOf(3021), uint32(73684));      // Rockbiter Weapon: Unleash Earth
    CHECK_EQ(Shaman::UnleashSpellOf(3345), uint32(73685));      // Earthliving Weapon: Unleash Life
    // No enchantment, and enchantments that are no imbue's, unleash nothing.
    for (uint32 enchantment : { 0u, 1u, 3u, 4u, 282u, 284u, 3020u, 3022u, 3344u, 3346u })
    {
        CHECK_EQ(Shaman::UnleashSpellOf(enchantment), uint32(0));
    }
}

TEST(ShamanUnleashElements_OnlyUnleashLifeIsCastAtAFriend)
{
    CHECK(Shaman::UnleashIsFriendly(73685));
    for (uint32 spellId : { 73681u, 73682u, 73683u, 73684u, 73680u, 0u })
    {
        CHECK(!Shaman::UnleashIsFriendly(spellId));
    }
}

TEST(ShamanUnleashElements_TheStrikingUnleashesGoToANeutralOrHostileCreatureAndToAPlayerOnlyWhenHostile)
{
    CHECK(Shaman::UnleashStrikes(true, false, false, false));     // a neutral creature (the Camel's faction 7)
    CHECK(Shaman::UnleashStrikes(true, false, true, false));      // a hostile creature
    CHECK(!Shaman::UnleashStrikes(true, false, false, true));     // a friendly creature
    CHECK(!Shaman::UnleashStrikes(true, true, false, false));     // a player of the other faction, no PvP
    CHECK(Shaman::UnleashStrikes(true, true, true, false));       // a duel or PvP opponent
    CHECK(!Shaman::UnleashStrikes(false, false, true, false));    // a unit he may not attack
}

TEST(ShamanUnleashElements_TwoDifferentImbuesGiveTwoSpellsMainHandFirstAndTheSameImbueGivesOne)
{
    uint32 spells[2] = { 0, 0 };

    CHECK_EQ(Shaman::UnleashSpellsFor(283, 5, spells), uint32(2));
    CHECK_EQ(spells[0], uint32(73681));
    CHECK_EQ(spells[1], uint32(73683));

    // The order follows the hands.
    CHECK_EQ(Shaman::UnleashSpellsFor(5, 283, spells), uint32(2));
    CHECK_EQ(spells[0], uint32(73683));
    CHECK_EQ(spells[1], uint32(73681));

    // The same imbue in both hands unleashes once ("only one will be unleashed").
    spells[0] = spells[1] = 0;
    CHECK_EQ(Shaman::UnleashSpellsFor(3345, 3345, spells), uint32(1));
    CHECK_EQ(spells[0], uint32(73685));
    CHECK_EQ(spells[1], uint32(0));

    // One imbue, in either hand.
    CHECK_EQ(Shaman::UnleashSpellsFor(2, 0, spells), uint32(1));
    CHECK_EQ(spells[0], uint32(73682));
    CHECK_EQ(Shaman::UnleashSpellsFor(0, 3021, spells), uint32(1));
    CHECK_EQ(spells[0], uint32(73684));

    // An enchantment that is no imbue's counts for nothing, and two of them are none.
    CHECK_EQ(Shaman::UnleashSpellsFor(999, 283, spells), uint32(1));
    CHECK_EQ(spells[0], uint32(73681));
    CHECK_EQ(Shaman::UnleashSpellsFor(0, 0, spells), uint32(0));
    CHECK_EQ(Shaman::UnleashSpellsFor(999, 999, spells), uint32(0));
}

TEST(ShamanUnleashElements_TheRowLeavesOtherEffectsAloneAndUnleashesNothingForACasterThatIsNoPlayer)
{
    SpellHandlerRegistry registry;
    Shaman::RegisterUnleashElements(registry);
    BareCreature caster;
    caster.Be(50249, 2);
    BareCreature target;
    target.Be(50249, 3);
    SpellRowStorage rowStorage;
    SpellEntry const& unleash = SpellRow(rowStorage, 73680);
    int32 value = 0;
    int32 word = 0;

    // Effect 1 is none of the row's.
    DummyEffectContext second(caster, &target, NULL, NULL, unleash, EFFECT_INDEX_1, value, ObjectGuid(), &target, word);
    CHECK(registry.Dispatch<DummyEffectHook>(73680, second).IsContinue());

    // A caster that is no player holds no imbue: effect 0 ends with nothing cast.
    DummyEffectContext first(caster, &target, NULL, NULL, unleash, EFFECT_INDEX_0, value, ObjectGuid(), &target, word);
    CHECK(registry.Dispatch<DummyEffectHook>(73680, first).IsContinue());
    CHECK_EQ(caster.Auras().GetSpellAuraHolderMap().size(), std::size_t(0));
    CHECK_EQ(target.Auras().GetSpellAuraHolderMap().size(), std::size_t(0));
    CHECK_EQ(value, int32(0));
    CHECK_EQ(word, int32(0));
}
