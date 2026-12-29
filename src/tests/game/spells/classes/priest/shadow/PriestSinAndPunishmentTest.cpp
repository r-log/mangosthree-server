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

/// Tests of priest/shadow/SinAndPunishment.cpp: its chance and cut by rank, its roll, its check-proc row that takes a
/// critical tick of Mind Flay only, its proc row that cuts the Shadowfiend's cooldown in the owner's store and reports
/// the cut to his client, and the removals of Vampiric Touch that fear nobody. The scripts run on bare Creatures
/// (update fields allocated; no world, map, template or AI); the spells whose effects a test reads are rows of the
/// test's own, put into the spell store by the test that reads them and taken out again. The cast of the fear needs
/// a map: scenario 1239 records it in play.

#include "support/TestHarness.h"
#include "spells/classes/priest/shadow/SinAndPunishment.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/AuraRemoveHook.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/data/SpellMgr.h"
#include "spells/auras/SpellAuras.h"
#include "spells/SpellCooldownMgr.h"
#include "data/dbc/DBCStores.h"
#include "data/dbc/DBCStructure.h"
#include "game/spells/classes/priest/PriestTestHelpers.h"
#include "Utilities/WorldClock.h"

#include <cstddef>
#include <ctime>
#include <vector>

using namespace PriestTests;

namespace
{
    uint32 const SHADOWFIEND = 34433;
    uint32 const MIND_FLAY = 15407;
    uint32 const MIND_SEAR_TICK = 49821;
    uint32 const MIND_BLAST = 8092;
    uint32 const SHADOW_WORD_PAIN = 589;

    /// What a periodic tick he deals and a hit he deals are, as the engine's proc flags name them.
    uint32 const DEALT_TICK = PROC_FLAG_ON_DO_PERIODIC;

    StoredSpell s_rankOne;
    StoredSpell s_rankTwo;

    // The client's two ranks of Sin and Punishment: effect 0 of 50 and 100, effect 1 of 5 and 10.
    void StoreRanks()
    {
        s_rankOne.Store(SIN_AND_PUNISHMENT_RANK_1, 50, 5, 0);
        s_rankTwo.Store(SIN_AND_PUNISHMENT_RANK_2, 100, 10, 0);
    }

    void ForgetRanks()
    {
        s_rankOne.Forget(SIN_AND_PUNISHMENT_RANK_1);
        s_rankTwo.Forget(SIN_AND_PUNISHMENT_RANK_2);
    }

    // The end the store holds for `spellId`; 0 when it holds none.
    int64 StoredEnd(SpellCooldownMgr const& cooldowns, uint32 spellId)
    {
        SpellCooldowns::const_iterator itr = cooldowns.GetSpellCooldownMap().find(spellId);
        return itr == cooldowns.GetSpellCooldownMap().end() ? 0 : itr->second.endMs;
    }

    // The cuts the proc reported to the priest's client, in order.
    std::vector<CooldownModifiedFact> s_cuts;

    // Sin and Punishment's proc on `priest`, of `rank`'s effect `eff`, for an event of `procSpell`, `procFlag` and
    // `procEx`, its cuts recorded.
    SpellAuraProcResult SinProc(SpellHandlerRegistry const& registry, BareCreature& priest, SpellCooldownMgr& cooldowns,
                                uint32 rank, SpellEffectIndex eff, uint32 procSpell, uint32 procFlag, uint32 procEx)
    {
        BareCreature other;
        HolderStorage storage;
        SpellRowStorage procRow;
        CooldownModifiedSink const sink = [](CooldownModifiedFact const& fact) { s_cuts.push_back(fact); };
        OnProcContext ctx(priest, &other, *sSpellStore.LookupEntry(rank), eff, AuraHandle(EmptyHolder(storage)),
                          &SpellRow(procRow, procSpell), procFlag, procEx, 4000, 5, ObjectGuid(), 0, NULL, cooldowns,
                          &sink);
        SpellHandlerOutcome<SpellAuraProcResult> outcome = registry.Dispatch<OnProcHook>(rank, ctx);
        CHECK(outcome.IsReturn());
        return outcome.GetValue();
    }
}

TEST(PriestVampiric_SinAndPunishmentReadsItsChanceAndCutFromTheRankItself)
{
    // Without the ranks in the store there is none of either.
    ForgetRanks();
    CHECK_EQ(Priest::SinAndPunishmentChance(SIN_AND_PUNISHMENT_RANK_1), int32(0));
    CHECK_EQ(Priest::SinAndPunishmentCut(SIN_AND_PUNISHMENT_RANK_2), int32(0));

    // The client's numbers: 50 and 100 percent, 5 and 10 seconds; no other spell is a rank.
    StoreRanks();
    CHECK_EQ(Priest::SinAndPunishmentChance(SIN_AND_PUNISHMENT_RANK_1), int32(50));
    CHECK_EQ(Priest::SinAndPunishmentChance(SIN_AND_PUNISHMENT_RANK_2), int32(100));
    CHECK_EQ(Priest::SinAndPunishmentCut(SIN_AND_PUNISHMENT_RANK_1), int32(5));
    CHECK_EQ(Priest::SinAndPunishmentCut(SIN_AND_PUNISHMENT_RANK_2), int32(10));
    CHECK_EQ(Priest::SinAndPunishmentChance(0), int32(0));
    CHECK_EQ(Priest::SinAndPunishmentChance(VAMPIRIC_TOUCH), int32(0));
    CHECK_EQ(Priest::SinAndPunishmentCut(VAMPIRIC_TOUCH), int32(0));
    ForgetRanks();

    // The rank a priest holds is the higher of the two, and none when he holds neither.
    BareCreature priest;
    CHECK_EQ(Priest::SinAndPunishmentRank(priest), uint32(0));
    HolderStorage first, second;
    Hold(priest, SIN_AND_PUNISHMENT_RANK_1, first);
    CHECK_EQ(Priest::SinAndPunishmentRank(priest), SIN_AND_PUNISHMENT_RANK_1);
    Hold(priest, SIN_AND_PUNISHMENT_RANK_2, second);
    CHECK_EQ(Priest::SinAndPunishmentRank(priest), SIN_AND_PUNISHMENT_RANK_2);
}

TEST(PriestVampiric_SinAndPunishmentFearsAtItsChanceAndAHundredPercentDrawsNoRoll)
{
    // A roll of 0 to 99 fears below the chance: at 50, the rolls 0 to 49 and no other.
    for (int32 roll = 0; roll < 100; ++roll)
    {
        CHECK_EQ(Priest::SinAndPunishmentFears(50, roll), roll < 50);
        CHECK(Priest::SinAndPunishmentFears(100, roll));
        CHECK(Priest::SinAndPunishmentFears(150, roll));
        CHECK(!Priest::SinAndPunishmentFears(0, roll));
        CHECK(!Priest::SinAndPunishmentFears(-50, roll));
    }

    // Only a dispel that a unit made, of a holder whose caster is known, fears.
    CHECK(Priest::SinAndPunishmentDispelFears(AURA_REMOVE_BY_DISPEL, true, true));
    CHECK(!Priest::SinAndPunishmentDispelFears(AURA_REMOVE_BY_DISPEL, false, true));
    CHECK(!Priest::SinAndPunishmentDispelFears(AURA_REMOVE_BY_DISPEL, true, false));
    for (AuraRemoveMode mode : { AURA_REMOVE_BY_DEFAULT, AURA_REMOVE_BY_STACK, AURA_REMOVE_BY_CANCEL,
                                 AURA_REMOVE_BY_DEATH, AURA_REMOVE_BY_EXPIRE, AURA_REMOVE_BY_SHIELD_BREAK,
                                 AURA_REMOVE_BY_DAMAGE })
    {
        CHECK(!Priest::SinAndPunishmentDispelFears(mode, true, true));
    }
}

TEST(PriestVampiric_ARemovalOfVampiricTouchThatFearsNobodyCastsNothing)
{
    // Each of these ends the row before the fear is cast, which a bare creature could not: a removal that is no dispel,
    // a dispel with no dispeller, a holder with no caster, and a caster who holds no rank (so a chance of 0).
    SpellHandlerRegistry registry;
    Priest::RegisterSinAndPunishment(registry);
    StoreRanks();
    BareCreature priest;
    BareCreature camel;
    BareCreature dispeller;
    HolderStorage storage;
    SpellRowStorage touchRow;
    SpellEntry const& touch = SpellRow(touchRow, VAMPIRIC_TOUCH);

    for (AuraRemoveMode mode : { AURA_REMOVE_BY_DEFAULT, AURA_REMOVE_BY_EXPIRE, AURA_REMOVE_BY_CANCEL })
    {
        AuraRemoveContext ctx(camel, &priest, touch, AuraHandle(EmptyHolder(storage)), mode, &dispeller);
        CHECK(registry.Dispatch<AuraRemoveHook>(VAMPIRIC_TOUCH, ctx).IsContinue());
    }
    AuraRemoveContext noDispeller(camel, &priest, touch, AuraHandle(EmptyHolder(storage)), AURA_REMOVE_BY_DISPEL);
    CHECK(noDispeller.dispeller == NULL);
    CHECK(registry.Dispatch<AuraRemoveHook>(VAMPIRIC_TOUCH, noDispeller).IsContinue());
    AuraRemoveContext noCaster(camel, NULL, touch, AuraHandle(EmptyHolder(storage)), AURA_REMOVE_BY_DISPEL, &dispeller);
    CHECK(registry.Dispatch<AuraRemoveHook>(VAMPIRIC_TOUCH, noCaster).IsContinue());
    AuraRemoveContext noRank(camel, &priest, touch, AuraHandle(EmptyHolder(storage)), AURA_REMOVE_BY_DISPEL, &dispeller);
    CHECK(registry.Dispatch<AuraRemoveHook>(VAMPIRIC_TOUCH, noRank).IsContinue());
    ForgetRanks();
}

TEST(PriestVampiric_SinAndPunishmentTakesACriticalTickOfMindFlayAndNoOtherEvent)
{
    // A critical periodic hit of Mind Flay, and nothing else.
    CHECK(Priest::SinAndPunishmentTakes(MIND_FLAY, DEALT_TICK, PROC_EX_CRITICAL_HIT));
    CHECK(Priest::SinAndPunishmentTakes(MIND_FLAY, DEALT_TICK | PROC_FLAG_TAKEN_ANY_DAMAGE,
                                        PROC_EX_CRITICAL_HIT | PROC_EX_PERIODIC_POSITIVE));
    CHECK(!Priest::SinAndPunishmentTakes(MIND_FLAY, DEALT_TICK, PROC_EX_NORMAL_HIT));
    CHECK(!Priest::SinAndPunishmentTakes(MIND_FLAY, DEALT_TICK, PROC_EX_NONE));
    CHECK(!Priest::SinAndPunishmentTakes(MIND_FLAY, DEALT_HIT, PROC_EX_CRITICAL_HIT));
    CHECK(!Priest::SinAndPunishmentTakes(MIND_FLAY, PROC_FLAG_ON_TAKE_PERIODIC, PROC_EX_CRITICAL_HIT));
    CHECK(!Priest::SinAndPunishmentTakes(MIND_SEAR_TICK, DEALT_TICK, PROC_EX_CRITICAL_HIT));
    CHECK(!Priest::SinAndPunishmentTakes(SHADOW_WORD_PAIN, DEALT_TICK, PROC_EX_CRITICAL_HIT));
    CHECK(!Priest::SinAndPunishmentTakes(MIND_BLAST, DEALT_HIT, PROC_EX_CRITICAL_HIT));
    CHECK(!Priest::SinAndPunishmentTakes(0, DEALT_TICK, PROC_EX_CRITICAL_HIT));
}

TEST(PriestVampiric_SinAndPunishmentsCheckProcRowLetsACriticalMindFlayTickThroughAndNoOtherEvent)
{
    SpellHandlerRegistry registry;
    Priest::RegisterSinAndPunishment(registry);
    BareCreature priest;
    BareCreature camel;
    HolderStorage storage;
    SpellRowStorage rankRow, flayRow, searRow;
    SpellEntry const& flay = SpellRow(flayRow, MIND_FLAY);
    SpellEntry const& sear = SpellRow(searRow, MIND_SEAR_TICK);

    struct Case
    {
        SpellEntry const* spell;
        uint32 flags;
        uint32 extra;
        bool taken;
    };
    Case const cases[] =
    {
        { &flay, DEALT_TICK, PROC_EX_CRITICAL_HIT, true },
        { &flay, DEALT_TICK, PROC_EX_NORMAL_HIT, false },
        { &flay, DEALT_HIT, PROC_EX_CRITICAL_HIT, false },
        { &sear, DEALT_TICK, PROC_EX_CRITICAL_HIT, false },
        { NULL, PROC_FLAG_SUCCESSFUL_MELEE_HIT, PROC_EX_CRITICAL_HIT, false },
    };
    for (uint32 rank : { SIN_AND_PUNISHMENT_RANK_1, SIN_AND_PUNISHMENT_RANK_2 })
    {
        for (Case const& one : cases)
        {
            CheckProcContext ctx(priest, &camel, SpellRow(rankRow, rank), AuraHandle(EmptyHolder(storage)), one.spell,
                                 one.flags, one.extra, 3000);
            SpellHandlerOutcome<bool> outcome = registry.Dispatch<CheckProcHook>(rank, ctx);
            CHECK(outcome.IsReturn());
            CHECK_EQ(outcome.GetValue(), one.taken);
        }
    }
}

TEST(PriestVampiric_SinAndPunishmentsProcRowCutsTheShadowfiendsCooldownByTheRanksSeconds)
{
    SpellHandlerRegistry registry;
    Priest::RegisterSinAndPunishment(registry);
    StoreRanks();
    BareCreature priest;

    // The Shadowfiend on a 300 s cooldown: a critical Mind Flay tick of the first rank takes 5 s off it, of the second
    // 10 s, and each tells his client the exact cut.
    s_cuts.clear();
    SpellCooldownMgr cooldowns;
    int64 const end = WorldClock::NowUnixMs() + 300 * 1000;
    cooldowns.AddSpellCooldown(SHADOWFIEND, 0, end);
    CHECK_EQ(int(SinProc(registry, priest, cooldowns, SIN_AND_PUNISHMENT_RANK_1, EFFECT_INDEX_1, MIND_FLAY, DEALT_TICK,
                         PROC_EX_CRITICAL_HIT)),
             int(SPELL_AURA_PROC_OK));
    CHECK_EQ(int64(StoredEnd(cooldowns, SHADOWFIEND)), int64(end - 5000));
    CHECK_EQ(int(SinProc(registry, priest, cooldowns, SIN_AND_PUNISHMENT_RANK_2, EFFECT_INDEX_1, MIND_FLAY, DEALT_TICK,
                         PROC_EX_CRITICAL_HIT)),
             int(SPELL_AURA_PROC_OK));
    CHECK_EQ(int64(StoredEnd(cooldowns, SHADOWFIEND)), int64(end - 15000));
    REQUIRE(s_cuts.size() == 2u);
    CHECK_EQ(s_cuts[0].spellId, SHADOWFIEND);
    CHECK_EQ(s_cuts[0].deltaMs, int32(-5000));
    CHECK_EQ(s_cuts[1].spellId, SHADOWFIEND);
    CHECK_EQ(s_cuts[1].deltaMs, int32(-10000));

    // A tick that is not critical, another spell's tick and a direct hit cut nothing and cannot trigger the aura; its
    // first effect, which is no aura, fails, and cuts nothing.
    CHECK_EQ(int(SinProc(registry, priest, cooldowns, SIN_AND_PUNISHMENT_RANK_2, EFFECT_INDEX_1, MIND_FLAY, DEALT_TICK,
                         PROC_EX_NORMAL_HIT)),
             int(SPELL_AURA_PROC_CANT_TRIGGER));
    CHECK_EQ(int(SinProc(registry, priest, cooldowns, SIN_AND_PUNISHMENT_RANK_2, EFFECT_INDEX_1, MIND_SEAR_TICK,
                         DEALT_TICK, PROC_EX_CRITICAL_HIT)),
             int(SPELL_AURA_PROC_CANT_TRIGGER));
    CHECK_EQ(int(SinProc(registry, priest, cooldowns, SIN_AND_PUNISHMENT_RANK_2, EFFECT_INDEX_1, MIND_FLAY, DEALT_HIT,
                         PROC_EX_CRITICAL_HIT)),
             int(SPELL_AURA_PROC_CANT_TRIGGER));
    CHECK_EQ(int(SinProc(registry, priest, cooldowns, SIN_AND_PUNISHMENT_RANK_2, EFFECT_INDEX_0, MIND_FLAY, DEALT_TICK,
                         PROC_EX_CRITICAL_HIT)),
             int(SPELL_AURA_PROC_FAILED));
    CHECK_EQ(int64(StoredEnd(cooldowns, SHADOWFIEND)), int64(end - 15000));
    CHECK_EQ(s_cuts.size(), std::size_t(2));

    // While the Shadowfiend is ready there is nothing to cut: the proc is still OK and tells no client.
    SpellCooldownMgr ready;
    CHECK_EQ(int(SinProc(registry, priest, ready, SIN_AND_PUNISHMENT_RANK_2, EFFECT_INDEX_1, MIND_FLAY, DEALT_TICK,
                         PROC_EX_CRITICAL_HIT)),
             int(SPELL_AURA_PROC_OK));
    CHECK_EQ(int64(StoredEnd(ready, SHADOWFIEND)), int64(0));
    CHECK_EQ(s_cuts.size(), std::size_t(2));

    // Another spell's cooldown is not touched.
    cooldowns.AddSpellCooldown(MIND_BLAST, 0, end);
    CHECK_EQ(int(SinProc(registry, priest, cooldowns, SIN_AND_PUNISHMENT_RANK_1, EFFECT_INDEX_1, MIND_FLAY, DEALT_TICK,
                         PROC_EX_CRITICAL_HIT)),
             int(SPELL_AURA_PROC_OK));
    CHECK_EQ(int64(StoredEnd(cooldowns, MIND_BLAST)), int64(end));
    CHECK_EQ(int64(StoredEnd(cooldowns, SHADOWFIEND)), int64(end - 20000));
    ForgetRanks();
}
