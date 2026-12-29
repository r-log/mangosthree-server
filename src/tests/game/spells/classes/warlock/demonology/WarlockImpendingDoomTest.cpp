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

/// Tests of the leaves of the warlock's impending doom (demonology/ImpendingDoom.cpp).

#include "support/TestHarness.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/auras/SpellAuras.h"
#include "data/stores/ServerSpellStore.h"
#include "entities/creature/Creature.h"
#include "data/dbc/DBCStores.h"
#include "data/dbc/DBCStructure.h"
#include "support/SpellHandlerGolden.h"
#include "entities/player/Player.h"
#include "session/WorldSession.h"
#include "spells/data/SpellMgr.h"
#include "spells/SpellCooldownMgr.h"
#include "Utilities/ObjectGuid.h"
#include "ai/CreatureAI.h"
#include "data/dbc/SharedDefines.h"
#include "spells/classes/warlock/affliction/BaneOfDoom.h"
#include "spells/classes/warlock/demonology/ImpendingDoom.h"
#include "spells/classes/warlock/demonology/ManaFeed.h"
#include "spells/handlers/SpellEffectScriptHandlers.h"
#include "game/spells/classes/warlock/WarlockTestHelpers.h"
#include "Utilities/WorldClock.h"

#include <cstddef>
#include <cstdint>
#include <ctime>
#include <utility>
#include <vector>

using namespace WarlockTests;

namespace
{
    uint32 const IMPENDING_DOOM_RANKS[] = { 85106, 85107, 85108 };

    uint32 const IMPENDING_DOOM_3 = 85108;

    uint32 const METAMORPHOSIS = 47241;

    // The Impending Doom stand-in the context's spell row is made from: an id no other test or store holds, since the effect
    // table the test adds to is global. Its first effect is the flat modifier (30), its second the seconds of the cut (15).
    uint32 const STAND_IN = 3002000;

    int32 const CUT_SECONDS = 15;

    uint32 const WARLOCK_COUNTER_PROC_TALENTS = 600074;

    // The stand-in's rows in the spell and effect stores, kept alive for the rest of the run.
    struct StoredRank
    {
        ServerSpell spell;
        SpellEffectEntry second;
    };

    StoredRank s_rank;

    // Puts the stand-in into the stores as the client's data holds the third rank: a flat modifier (30) and a dummy effect of
    // CUT_SECONDS.
    SpellEntry const& StoreRank()
    {
        static bool effects = false;
        s_rank.spell.Entry().ID = STAND_IN;
        if (!effects)
        {
            effects = true;
            SpellEffectEntry& first = s_rank.spell.effect;
            first = SpellEffectEntry();
            first.SpellID = STAND_IN;
            first.EffectIndex = 0;
            first.Effect = SPELL_EFFECT_APPLY_AURA;
            first.EffectAura = SPELL_AURA_ADD_FLAT_MODIFIER;
            first.EffectBasePoints = 30;
            AddSpellEffectEntry(&first);
            s_rank.second = SpellEffectEntry();
            s_rank.second.SpellID = STAND_IN;
            s_rank.second.EffectIndex = 1;
            s_rank.second.Effect = SPELL_EFFECT_DUMMY;
            s_rank.second.EffectBasePoints = CUT_SECONDS;
            AddSpellEffectEntry(&s_rank.second);
        }
        sSpellStore.SetEntry(STAND_IN, &s_rank.spell.Entry());
        return *sSpellStore.LookupEntry(STAND_IN);
    }

    // Takes the stand-in out of the spell store again (its effect rows stay in the effect map, unreachable without its row).
    void ForgetRank()
    {
        sSpellStore.SetEntry(STAND_IN, NULL);
    }

    // The cuts the row reported to the warlock's client, in order.
    std::vector<CooldownModifiedFact> s_cuts;

    // The row of Impending Doom's third rank (the game's table) for an event of `procEx` at effect `index` of the aura
    // `owner` holds, with `cooldowns` as the store and, when `withSink`, the client's sink; the outcome the table answers.
    SpellAuraProcResult ImpendingDoomProc(BareCreature& owner, SpellCooldownMgr& cooldowns, SpellEffectIndex index,
                                          uint32 procEx, bool withSink)
    {
        SpellEntry const& rank = StoreRank();
        BareCreature victim;
        victim.Be(CAMEL_ENTRY, VICTIM_COUNTER_PROC_TALENTS);
        HolderStorage storage;
        SpellAuraHolder& holder = EmptyHolder(storage);
        SpellRowStorage procRow;
        CooldownModifiedSink const sink = [](CooldownModifiedFact const& fact) { s_cuts.push_back(fact); };
        OnProcContext ctx(owner, &victim, rank, index, AuraHandle(holder), &SpellRow(procRow, 686),
                          PROC_FLAG_SUCCESSFUL_NEGATIVE_SPELL_HIT, procEx, 0, 30, ObjectGuid(), 0, NULL, cooldowns,
                          withSink ? &sink : NULL);
        SpellHandlerOutcome<SpellAuraProcResult> outcome =
            SpellHandlerRegistry::Game().Dispatch<OnProcHook>(IMPENDING_DOOM_3, ctx);
        CHECK(outcome.IsReturn());
        return outcome.GetValue();
    }
}

TEST(WarlockProcTalents_TheCutIsTheTalentsSecondsInMilliseconds)
{
    CHECK_EQ(Warlock::ImpendingDoomCutMs(15), uint32(15000));
    CHECK_EQ(Warlock::ImpendingDoomCutMs(1), uint32(1000));
    CHECK_EQ(Warlock::ImpendingDoomCutMs(0), uint32(0));
    CHECK_EQ(Warlock::ImpendingDoomCutMs(-15), uint32(0));
    // A value too large for the milliseconds stops at the largest there are.
    CHECK_EQ(Warlock::ImpendingDoomCutMs(INT32_MAX), UINT32_MAX);
}

TEST(WarlockProcTalents_ImpendingDoomTakesTheHitOfTheFirstEffectAndNotTheEndOfACast)
{
    // The first effect, at a normal or a critical hit.
    CHECK(Warlock::ImpendingDoomTakes(EFFECT_INDEX_0, PROC_EX_NORMAL_HIT));
    CHECK(Warlock::ImpendingDoomTakes(EFFECT_INDEX_0, PROC_EX_CRITICAL_HIT));
    // The end of a cast reaches a modifier aura's row too (a spell with a damage effect is cut at the end of its cast and at
    // each hit), and is no hit: one cut a cast at most.
    CHECK(!Warlock::ImpendingDoomTakes(EFFECT_INDEX_0, PROC_EX_CAST_END));
    CHECK(!Warlock::ImpendingDoomTakes(EFFECT_INDEX_0, 0));
    // The second effect holds the seconds; it is no proc, at a hit or otherwise.
    CHECK(!Warlock::ImpendingDoomTakes(EFFECT_INDEX_1, PROC_EX_NORMAL_HIT));
    CHECK(!Warlock::ImpendingDoomTakes(EFFECT_INDEX_2, PROC_EX_CRITICAL_HIT));
}

TEST(WarlockProcTalents_BaneOfDoomSummonsAtTheChanceTheWarlocksTalentLeavesIt)
{
    // The rows are as they were: the tick row and the summon's target row.
    SpellHandlerRegistry registry;
    CHECK_EQ(Warlock::RegisterBaneOfDoom(registry), uint32(2));

    // The draw at the base 20 and at the ranks' 30, 40 and 50, typed here (Impending Doom's +10, +20, +30): the draws
    // 0 to 99 below the chance. The warlock's chance itself (BaneOfDoom.cpp's DoomChance) is read by scenario 1347.
    for (int32 chance : { 20, 30, 40, 50 })
    {
        uint32 hits = 0;
        for (int32 roll = 0; roll < 100; ++roll)
        {
            bool const summons = Warlock::BaneOfDoomSummons(chance, roll);
            CHECK_EQ(summons, roll < chance);
            hits += summons ? 1 : 0;
        }
        CHECK_EQ(hits, uint32(chance));
    }
    CHECK(Warlock::BaneOfDoomSummons(50, 49));
    CHECK(!Warlock::BaneOfDoomSummons(50, 50));
}

TEST(WarlockProcTalents_TheFilesHoldTheirRowsInTheGameAndTheGoldenHoldsTheirKeys)
{
    // Impending Doom: the on-proc row of each of the three ranks; Mana Feed: the on-proc row of the demons' passive. No
    // default, and nothing at any other hook.
    SpellHandlerRegistry registry;
    CHECK_EQ(Warlock::RegisterImpendingDoom(registry), uint32(3));
    CHECK_EQ(Warlock::RegisterManaFeed(registry), uint32(1));
    CHECK_EQ(registry.Count(), std::size_t(4));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(OnProcHook::Key), std::size_t(4));

    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    for (uint32 spellId : IMPENDING_DOOM_RANKS)
    {
        CHECK(registry.Find<OnProcHook>(spellId) != NULL);
        CHECK(game.Find<OnProcHook>(spellId) == registry.Find<OnProcHook>(spellId));
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(OnProcHook::Key), spellId)));
        // The three ranks run one body.
        CHECK(registry.Find<OnProcHook>(spellId) == registry.Find<OnProcHook>(IMPENDING_DOOM_RANKS[0]));
        CHECK(registry.Find<CheckProcHook>(spellId) == NULL);
        CHECK(registry.Find<AuraApplyHook>(spellId) == NULL);
    }
    CHECK(registry.Find<OnProcHook>(MANA_FEED_PASSIVE) != NULL);
    CHECK(game.Find<OnProcHook>(MANA_FEED_PASSIVE) == registry.Find<OnProcHook>(MANA_FEED_PASSIVE));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(OnProcHook::Key), MANA_FEED_PASSIVE)));
    CHECK(registry.Find<CheckProcHook>(MANA_FEED_PASSIVE) == NULL);

    // The gift, the talent's two ranks and Metamorphosis hold none of these rows.
    for (uint32 spellId : { uint32(91706), uint32(30326), uint32(85175), METAMORPHOSIS })
    {
        CHECK(registry.Find<OnProcHook>(spellId) == NULL);
        CHECK(game.Find<OnProcHook>(spellId) == NULL);
    }
}

TEST(WarlockProcTalents_ImpendingDoomsRowCutsMetamorphosisAtAHitAndAtNothingElse)
{
    BareCreature warlock;
    warlock.Be(2961, WARLOCK_COUNTER_PROC_TALENTS);
    CHECK_EQ(StoreRank().CalculateSimpleValue(EFFECT_INDEX_1), CUT_SECONDS);

    // Metamorphosis runs, 180 s from now.
    s_cuts.clear();
    SpellCooldownMgr cooldowns;
    int64 const end = WorldClock::NowUnixMs() + 180 * 1000;
    cooldowns.AddSpellCooldown(METAMORPHOSIS, 0, end);

    // The second effect and the end of a cast are no proc: nothing cut, nothing told.
    CHECK_EQ(int(ImpendingDoomProc(warlock, cooldowns, EFFECT_INDEX_1, PROC_EX_NORMAL_HIT, true)),
             int(SPELL_AURA_PROC_CANT_TRIGGER));
    CHECK_EQ(int(ImpendingDoomProc(warlock, cooldowns, EFFECT_INDEX_0, PROC_EX_CAST_END, true)),
             int(SPELL_AURA_PROC_CANT_TRIGGER));
    CHECK_EQ(int64(cooldowns.GetSpellCooldownDelayMs(METAMORPHOSIS, 0)), int64(end));
    CHECK(s_cuts.empty());

    // A hit: the 15 s off the store and the client told the exact cut.
    CHECK_EQ(int(ImpendingDoomProc(warlock, cooldowns, EFFECT_INDEX_0, PROC_EX_NORMAL_HIT, true)), int(SPELL_AURA_PROC_OK));
    CHECK_EQ(int64(cooldowns.GetSpellCooldownDelayMs(METAMORPHOSIS, 0)), int64(end - CUT_SECONDS * 1000));
    REQUIRE(s_cuts.size() == 1u);
    CHECK_EQ(s_cuts[0].spellId, METAMORPHOSIS);
    CHECK_EQ(s_cuts[0].deltaMs, int32(-15000));

    // A critical hit cuts as well.
    CHECK_EQ(int(ImpendingDoomProc(warlock, cooldowns, EFFECT_INDEX_0, PROC_EX_CRITICAL_HIT, true)), int(SPELL_AURA_PROC_OK));
    CHECK_EQ(int64(cooldowns.GetSpellCooldownDelayMs(METAMORPHOSIS, 0)), int64(end - 2 * CUT_SECONDS * 1000));
    CHECK_EQ(s_cuts.size(), std::size_t(2));

    // A cooldown with less than the cut left ends; a ready Metamorphosis has nothing to cut (FAILED, nothing told).
    SpellCooldownMgr nearlyReady;
    nearlyReady.AddSpellCooldown(METAMORPHOSIS, 0, WorldClock::NowUnixMs() + 10 * 1000);
    CHECK_EQ(int(ImpendingDoomProc(warlock, nearlyReady, EFFECT_INDEX_0, PROC_EX_NORMAL_HIT, true)), int(SPELL_AURA_PROC_OK));
    CHECK_EQ(int64(nearlyReady.GetSpellCooldownDelayMs(METAMORPHOSIS, 0)), int64(0));
    CHECK_EQ(s_cuts.size(), std::size_t(3));
    SpellCooldownMgr ready;
    CHECK_EQ(int(ImpendingDoomProc(warlock, ready, EFFECT_INDEX_0, PROC_EX_NORMAL_HIT, true)), int(SPELL_AURA_PROC_FAILED));
    CHECK_EQ(s_cuts.size(), std::size_t(3));

    // A unit with no client sink (not a player) cuts nothing, whatever its store holds.
    SpellCooldownMgr running;
    running.AddSpellCooldown(METAMORPHOSIS, 0, end);
    CHECK_EQ(int(ImpendingDoomProc(warlock, running, EFFECT_INDEX_0, PROC_EX_NORMAL_HIT, false)), int(SPELL_AURA_PROC_FAILED));
    CHECK_EQ(int64(running.GetSpellCooldownDelayMs(METAMORPHOSIS, 0)), int64(end));
    ForgetRank();
}
