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

/// Tests of spells/classes/shaman/restoration/AncestralAwakening.cpp: the six rows it registers (three on-proc rows, a
/// target-selection and a dummy-effect row on 52759, a done row on 52752; all in the game's table and the golden too),
/// the amount by rank, the pick over a list by health (the first within 40 yards, a far unit passed over, none when all
/// are far), and what each row answers outside a cast. The pick's fill, pets included, is the engine's: the one Circle
/// of Healing takes (SelectTargetsContext::RaidOrPartyByHealthWithPets). The heal on a live raid, the 40 yards and the
/// mastery are recorded by scenario 1728; the pet by the capture's fact the file's header names.

#include "TestHarness.h"
#include "spells/classes/shaman/restoration/AncestralAwakening.h"
#include "spells/SpellCooldownMgr.h"
#include "spells/SpellScriptHooks.h"
#include "spells/data/SpellMgr.h"
#include "spells/handlers/SpellEffectDummyHandlers.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/shaman/ShamanTestHelpers.h"
#include "SpellHandlerGolden.h"

#include <cstddef>
#include <cstdint>
#include <list>
#include <utility>
#include <vector>

using namespace ShamanTests;

namespace
{
    uint32 const ANCESTRAL_AWAKENING_RANKS[] = { 51556, 51557, 51558 };
    uint32 const AWAKENING_PICK = 52759;
    uint32 const AWAKENING_HEAL = 52752;

    /// What the on-proc row of 51558 answers at effect `eff` for a critical Greater Healing Wave on `owner`: -1 for a
    /// body that continues, 1 for Return(OK), 0 for Return(FAILED). Only the effects the row leaves to the engine are asked.
    int ProcAnswer(SpellHandlerRegistry& registry, BareCreature& owner, SpellEffectIndex eff)
    {
        SpellRowStorage auraStorage;
        SpellEntry const& aura = SpellRow(auraStorage, 51558);
        SpellRowStorage eventStorage;
        SpellEntry const& event = SpellRow(eventStorage, 77472);
        HolderStorage holderStorage;
        SpellCooldownMgr cooldowns;
        OnProcContext ctx(owner, NULL, aura, eff, AuraHandle(EmptyHolder(holderStorage)), &event,
                          PROC_FLAG_SUCCESSFUL_POSITIVE_SPELL, PROC_EX_CRITICAL_HIT, 5000, 30, ObjectGuid(), 0, NULL,
                          cooldowns);
        SpellHandlerOutcome<SpellAuraProcResult> const outcome = registry.Dispatch<OnProcHook>(51558, ctx);
        if (!outcome.IsReturn())
        {
            return -1;
        }
        return outcome.GetValue() == SPELL_AURA_PROC_OK ? 1 : 0;
    }
}

TEST(ShamanAncestralAwakening_TheFileHoldsItsSixRowsInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Shaman::RegisterAncestralAwakening(registry), uint32(6));
    CHECK_EQ(registry.Count(), std::size_t(6));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(OnProcHook::Key), std::size_t(3));
    CHECK_EQ(registry.CountAt(SelectTargetsHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(DummyEffectHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(DamageDoneHook::Key), std::size_t(1));
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    for (uint32 rank : ANCESTRAL_AWAKENING_RANKS)
    {
        CHECK(registry.Find<OnProcHook>(rank) != NULL);
        CHECK(game.Find<OnProcHook>(rank) == registry.Find<OnProcHook>(rank));
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(OnProcHook::Key), rank)));
    }
    // The ranks share one body
    CHECK(registry.Find<OnProcHook>(51556) == registry.Find<OnProcHook>(51558));
    CHECK(registry.Find<OnProcHook>(51557) == registry.Find<OnProcHook>(51558));
    CHECK(registry.Find<SelectTargetsHook>(AWAKENING_PICK) != NULL);
    CHECK(registry.Find<DummyEffectHook>(AWAKENING_PICK) != NULL);
    CHECK(registry.Find<DamageDoneHook>(AWAKENING_HEAL) != NULL);
    CHECK(game.Find<SelectTargetsHook>(AWAKENING_PICK) == registry.Find<SelectTargetsHook>(AWAKENING_PICK));
    CHECK(game.Find<DummyEffectHook>(AWAKENING_PICK) == registry.Find<DummyEffectHook>(AWAKENING_PICK));
    CHECK(game.Find<DamageDoneHook>(AWAKENING_HEAL) == registry.Find<DamageDoneHook>(AWAKENING_HEAL));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(SelectTargetsHook::Key), AWAKENING_PICK)));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(DummyEffectHook::Key), AWAKENING_PICK)));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(DamageDoneHook::Key), AWAKENING_HEAL)));
    // The legacy rows are gone: the generic dummy-effect label of 52759 and nothing else at the heal
    CHECK(!SpellHandlerGolden::Holds(std::make_pair(uint32(SpellEffectDummyGenericSite::Key), AWAKENING_PICK)));
    CHECK(game.Find<SpellEffectDummyGenericSite>(AWAKENING_PICK) == NULL);
    CHECK(registry.Find<OnProcHook>(AWAKENING_PICK) == NULL);
    CHECK(registry.Find<OnProcHook>(AWAKENING_HEAL) == NULL);
}

TEST(ShamanAncestralAwakening_TheAmountIsTheRanksPercentOfTheWholeHealRoundedDown)
{
    // The three ranks at the engine's own arithmetic: the percent times the heal over 100
    CHECK_EQ(Shaman::AncestralAwakeningAmount(10, 68756), int32(6875));
    CHECK_EQ(Shaman::AncestralAwakeningAmount(20, 68756), int32(13751));
    CHECK_EQ(Shaman::AncestralAwakeningAmount(30, 68756), int32(20626));
    // No percent or no heal, nothing; no overflow at the largest heal
    CHECK_EQ(Shaman::AncestralAwakeningAmount(0, 68756), int32(0));
    CHECK_EQ(Shaman::AncestralAwakeningAmount(-30, 68756), int32(0));
    CHECK_EQ(Shaman::AncestralAwakeningAmount(30, 0), int32(0));
    CHECK_EQ(Shaman::AncestralAwakeningAmount(30, 0xFFFFFFFFu), int32(1288490188));
    CHECK_EQ(Shaman::AncestralAwakeningAmount(100, 0xFFFFFFFFu), INT32_MAX);
}

TEST(ShamanAncestralAwakening_ThePickIsTheFirstUnitWithinReachInTheHealthOrder)
{
    // The list comes by health, the lowest percent first: the pick is the first within 40 yards of him
    CHECK_EQ(Shaman::AwakeningPickIndex(std::vector<float>{ 20.0f, 45.0f, 10.0f }, 40.0f), 0);
    // A far unit first (45 yards, the lowest in health) is passed over for the next in reach: the pet or the member
    CHECK_EQ(Shaman::AwakeningPickIndex(std::vector<float>{ 45.0f, 20.0f, 10.0f }, 40.0f), 1);
    CHECK_EQ(Shaman::AwakeningPickIndex(std::vector<float>{ 45.0f, 41.0f, 39.5f }, 40.0f), 2);
    // The edge is in reach: exactly 40 yards
    CHECK_EQ(Shaman::AwakeningPickIndex(std::vector<float>{ 40.0f }, 40.0f), 0);
    CHECK_EQ(Shaman::AwakeningPickIndex(std::vector<float>{ 40.01f }, 40.0f), -1);
    // None in reach, or an empty list: none
    CHECK_EQ(Shaman::AwakeningPickIndex(std::vector<float>{ 45.0f, 50.0f }, 40.0f), -1);
    CHECK_EQ(Shaman::AwakeningPickIndex(std::vector<float>(), 40.0f), -1);
}

TEST(ShamanAncestralAwakening_AnEmptyListStaysEmptyAndNoUnitIsPickedFromNone)
{
    BareCreature shaman;
    shaman.Be(50249, 12);
    std::list<Unit*> targets;
    Shaman::AwakeningPick(targets, shaman, 40.0f);
    CHECK(targets.empty());
}

TEST(ShamanAncestralAwakening_TheTargetRowEndsTheListOutsideACastAndLeavesAnotherEffect)
{
    SpellHandlerRegistry registry;
    Shaman::RegisterAncestralAwakening(registry);
    BareCreature shaman;
    shaman.Be(50249, 12);
    BareCreature first;
    first.Be(50249, 13);
    BareCreature second;
    second.Be(50249, 14);
    SpellRowStorage row;
    SpellEntry const& spell = SpellRow(row, AWAKENING_PICK);
    uint32 maxTargets = 7;

    // Effect 0: the engine's fill is asked for, which a context outside a cast answers with an empty list; the row ends
    // the target selection (the list is final) and leaves the target limit as it was
    std::list<Unit*> targets;
    targets.push_back(&first);
    targets.push_back(&second);
    SelectTargetsContext effect0(shaman, spell, EFFECT_INDEX_0, TARGET_ALL_RAID_AROUND_CASTER, targets, maxTargets);
    CHECK(registry.Dispatch<SelectTargetsHook>(AWAKENING_PICK, effect0).IsReturn());
    CHECK(targets.empty());
    CHECK_EQ(maxTargets, uint32(7));

    // Another effect of the spell is left to the engine, its list as it was
    targets.push_back(&first);
    targets.push_back(&second);
    SelectTargetsContext effect1(shaman, spell, EFFECT_INDEX_1, TARGET_ALL_RAID_AROUND_CASTER, targets, maxTargets);
    CHECK(registry.Dispatch<SelectTargetsHook>(AWAKENING_PICK, effect1).IsContinue());
    CHECK_EQ(targets.size(), std::size_t(2));
}

TEST(ShamanAncestralAwakening_TheEffectRowHealsNobodyWithNoTargetOrNoValueAndLeavesAnotherEffect)
{
    SpellHandlerRegistry registry;
    Shaman::RegisterAncestralAwakening(registry);
    BareCreature shaman;
    shaman.Be(50249, 12);
    BareCreature healed;
    healed.Be(50249, 15);
    SpellRowStorage row;
    SpellEntry const& spell = SpellRow(row, AWAKENING_PICK);
    int32 word = 0;

    // No target: the effect ends and casts nothing
    int32 value = 6000;
    DummyEffectContext none(shaman, NULL, NULL, NULL, spell, EFFECT_INDEX_0, value, ObjectGuid(), NULL, word);
    CHECK(registry.Dispatch<DummyEffectHook>(AWAKENING_PICK, none).IsReturn());
    // A value of 0 heals nobody: the effect ends and casts nothing
    int32 empty = 0;
    DummyEffectContext zero(shaman, &healed, NULL, NULL, spell, EFFECT_INDEX_0, empty, ObjectGuid(), NULL, word);
    CHECK(registry.Dispatch<DummyEffectHook>(AWAKENING_PICK, zero).IsReturn());
    CHECK(healed.GetSpellAuraHolderMap().empty());
    // Another effect of the spell is left to the engine
    DummyEffectContext other(shaman, &healed, NULL, NULL, spell, EFFECT_INDEX_1, value, ObjectGuid(), NULL, word);
    CHECK(registry.Dispatch<DummyEffectHook>(AWAKENING_PICK, other).IsContinue());
}

TEST(ShamanAncestralAwakening_TheDoneRowLeavesTheMultiplierOfACasterWithNoMastery)
{
    SpellHandlerRegistry registry;
    Shaman::RegisterAncestralAwakening(registry);
    BareCreature shaman;
    shaman.Be(50249, 12);
    BareCreature healed;
    healed.Be(50249, 15);
    SpellRowStorage row;
    SpellEntry const& spell = SpellRow(row, AWAKENING_HEAL);
    // A caster that is no player takes no Deep Healing: the multiplier stays whole, and the row continues
    float multiplier = 1.0f;
    DamageDoneContext ctx(shaman, healed, spell, HEAL, multiplier);
    CHECK(registry.Dispatch<DamageDoneHook>(AWAKENING_HEAL, ctx).IsContinue());
    CHECK(multiplier == 1.0f);
}

TEST(ShamanAncestralAwakening_TheProcRowLeavesTheTalentsOtherEffectsToTheEngine)
{
    SpellHandlerRegistry registry;
    Shaman::RegisterAncestralAwakening(registry);
    BareCreature shaman;
    shaman.Be(50249, 12);
    CHECK_EQ(ProcAnswer(registry, shaman, EFFECT_INDEX_1), -1);
    CHECK_EQ(ProcAnswer(registry, shaman, EFFECT_INDEX_2), -1);
    CHECK(shaman.GetSpellAuraHolderMap().empty());
}
