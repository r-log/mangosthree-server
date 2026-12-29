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

/// Tests of warrior/arms/SuddenDeath.cpp: the five rows it registers (the check-proc and on-proc rows of both ranks and
/// the buff's after-cast row), in the game's table too; the events the check-proc row refuses (Heroic Throw, Execute,
/// Slam's hit and Retaliation's counterattack) and lets through (a white swing and every other spell); the on-proc row,
/// which ends Colossus Smash's cooldown in the owner's store, tells his client the cut and leaves the aura's other
/// effect alone; and the rage Execute keeps, 50 for rank 1 and 100 for rank 2. Scenario 1902 records the proc from an
/// ability and from a Bladestorm tick, each with a forced land, and Execute's rage.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "game/spells/classes/warrior/WarriorTestHelpers.h"
#include "spells/classes/warrior/arms/SuddenDeath.h"
#include "spells/classes/warrior/arms/ColossusSmash.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/auras/SpellAuras.h"
#include "spells/data/SpellMgr.h"
#include "spells/SpellCooldownMgr.h"
#include "data/stores/ServerSpellStore.h"
#include "entities/creature/Creature.h"
#include "data/dbc/DBCStores.h"
#include "data/dbc/DBCStructure.h"
#include "spells/hooks/AfterCastHook.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/OnProcHook.h"
#include "entities/unit/UnitAuras.h"
#include "Utilities/WorldClock.h"

#include <cstddef>
#include <ctime>
#include <utility>
#include <vector>

namespace
{
    uint32 const RANKS[] = { 29723, 29725 };

    // The SpellCooldowns.dbc row the test's Colossus Smash names: { category 0, recovery 20000 ms, start recovery 0 }.
    uint32 const kSmashCooldownsId = 9430100;
    SpellCooldownsEntry s_smashCooldowns = { 0, 20000, 0 };

    // A creature with its update fields allocated and no world, map, template or AI. The holders HoldAura put in the
    // holder map are the test's own and leave the map first.
    class BareCreature : public Creature
    {
        public:
            BareCreature()
            {
                _InitValues();
            }

            ~BareCreature()
            {
                Auras().GetSpellAuraHolderMap().clear();
                delete[] m_uint32Values;
                m_uint32Values = NULL;
            }

            void HoldAura(uint32 spellId, SpellAuraHolder& holder)
            {
                Auras().AddHolder(spellId, &holder);
            }
    };

    struct SpellRowStorage
    {
        alignas(SpellEntry) unsigned char bytes[sizeof(SpellEntry)];
    };

    struct HolderStorage
    {
        alignas(SpellAuraHolder) unsigned char bytes[sizeof(SpellAuraHolder)];
    };

    // A Spell.dbc row with only its id, which the contexts name; it is not in the spell store.
    SpellEntry const& SpellRow(SpellRowStorage& storage, uint32 spellId)
    {
        for (unsigned char& byte : storage.bytes)
        {
            byte = 0;
        }
        SpellEntry* row = reinterpret_cast<SpellEntry*>(storage.bytes);
        row->ID = spellId;
        return *row;
    }

    // A holder's storage without its constructor, every byte 0: it has no aura and is only named by the contexts.
    SpellAuraHolder& EmptyHolder(HolderStorage& storage)
    {
        for (unsigned char& byte : storage.bytes)
        {
            byte = 0;
        }
        return *reinterpret_cast<SpellAuraHolder*>(storage.bytes);
    }

    // The spells the tests put in the store: Colossus Smash with its 20 s, and both ranks with the first effect's rage.
    ServerSpell s_smash;
    ServerSpell s_ranks[2];
    SpellEffectEntry s_rankEffects[2];

    void StoreSpells()
    {
        static bool effects = false;
        if (!effects)
        {
            effects = true;
            int32 const kept[2] = { 5, 10 };
            for (uint32 i = 0; i < 2; ++i)
            {
                s_rankEffects[i] = SpellEffectEntry();
                s_rankEffects[i].SpellID = RANKS[i];
                s_rankEffects[i].EffectIndex = 0;
                s_rankEffects[i].EffectBasePoints = kept[i];
                AddSpellEffectEntry(&s_rankEffects[i]);
            }
            sSpellCooldownsStore.SetEntry(kSmashCooldownsId, &s_smashCooldowns);
        }
        s_smash.Entry().ID = Warrior::COLOSSUS_SMASH;
        s_smash.Entry().CooldownsID = kSmashCooldownsId;
        sSpellStore.SetEntry(Warrior::COLOSSUS_SMASH, &s_smash.Entry());
        for (uint32 i = 0; i < 2; ++i)
        {
            s_ranks[i].Entry().ID = RANKS[i];
            sSpellStore.SetEntry(RANKS[i], &s_ranks[i].Entry());
        }
    }

    void ForgetSpells()
    {
        sSpellStore.SetEntry(Warrior::COLOSSUS_SMASH, NULL);
        for (uint32 rank : RANKS)
        {
            sSpellStore.SetEntry(rank, NULL);
        }
    }

    // A holder of `spellId`, from the store, that `target` cast on itself, put in its holder map.
    void HoldSelfCast(uint32 spellId, BareCreature& target)
    {
        SpellAuraHolder* holder = new SpellAuraHolder(sSpellStore.LookupEntry(spellId), &target, NULL, NULL, NULL);
        target.HoldAura(spellId, *holder);
    }

    // The end the store holds for `spellId`; 0 when it holds none.
    int64 StoredEnd(SpellCooldownMgr const& cooldowns, uint32 spellId)
    {
        SpellCooldowns::const_iterator itr = cooldowns.GetSpellCooldownMap().find(spellId);
        return itr == cooldowns.GetSpellCooldownMap().end() ? 0 : itr->second.endMs;
    }

    // The cuts the proc reported to the warrior's client, in order.
    std::vector<CooldownModifiedFact> s_cuts;

    // The on-proc row of `rank`'s effect `eff` on a warrior with `cooldowns`, for a white swing; true when the row let
    // the proc go on to the handler that casts the buff (it only cuts).
    bool ProcGoesOn(SpellHandlerRegistry const& registry, SpellCooldownMgr& cooldowns, uint32 rank, SpellEffectIndex eff)
    {
        BareCreature warrior;
        BareCreature other;
        SpellRowStorage auraRow;
        HolderStorage storage;
        CooldownModifiedSink const sink = [](CooldownModifiedFact const& fact) { s_cuts.push_back(fact); };
        OnProcContext ctx(warrior, &other, SpellRow(auraRow, rank), eff, AuraHandle(EmptyHolder(storage)), NULL,
                          PROC_FLAG_SUCCESSFUL_MELEE_HIT, PROC_EX_NORMAL_HIT, 100, 5, ObjectGuid(), 0, NULL, cooldowns,
                          &sink);
        SpellHandlerOutcome<SpellAuraProcResult> const outcome = registry.Dispatch<OnProcHook>(rank, ctx);
        return outcome.IsContinue();
    }
}

TEST(WarriorSuddenDeath_TheFileHoldsFiveRowsInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Warrior::RegisterSuddenDeath(registry), uint32(5));
    CHECK_EQ(registry.Count(), std::size_t(5));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(CheckProcHook::Key), std::size_t(2));
    CHECK_EQ(registry.CountAt(OnProcHook::Key), std::size_t(2));
    CHECK_EQ(registry.CountAt(AfterCastHook::Key), std::size_t(1));
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    for (uint32 rank : RANKS)
    {
        CHECK(registry.Find<CheckProcHook>(rank) != NULL);
        CHECK(registry.Find<OnProcHook>(rank) != NULL);
        CHECK(game.Find<CheckProcHook>(rank) == registry.Find<CheckProcHook>(rank));
        CHECK(game.Find<OnProcHook>(rank) == registry.Find<OnProcHook>(rank));
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(CheckProcHook::Key), rank)));
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(OnProcHook::Key), rank)));
    }
    CHECK(registry.Find<AfterCastHook>(Warrior::SUDDEN_DEATH_BUFF) == &Warrior::ExtraChargeAfterCast);
    CHECK(game.Find<AfterCastHook>(Warrior::SUDDEN_DEATH_BUFF) == registry.Find<AfterCastHook>(Warrior::SUDDEN_DEATH_BUFF));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AfterCastHook::Key), Warrior::SUDDEN_DEATH_BUFF)));
    CHECK_EQ(Warrior::SUDDEN_DEATH_RANK_1, uint32(29723));
    CHECK_EQ(Warrior::SUDDEN_DEATH_RANK_2, uint32(29725));
    CHECK_EQ(Warrior::SUDDEN_DEATH_BUFF, uint32(52437));
    CHECK_EQ(Warrior::T10_MELEE_4P_BONUS, uint32(70847));
    CHECK_EQ(Warrior::EXTRA_CHARGE, uint32(70849));
}

TEST(WarriorSuddenDeath_HeroicThrowExecuteSlamsHitAndRetaliationsStrikeNeverStartItAndEveryOtherMeleeHitDoes)
{
    for (uint32 spellId : { 57755u, 5308u, 50782u, 20240u })
    {
        CHECK(!Warrior::SuddenDeathProcsFrom(spellId));
    }
    // a white swing (0), Heroic Strike, Cleave, Mortal Strike, Overpower, Whirlwind, Bladestorm's whirlwind, Colossus
    // Smash, Opportunity Strike (an aura's cast, which ProcTables.cpp lets start procs because the retail sniff shows
    // Sudden Death after it), Victory Rush, Sweeping Strikes' copy and Slam itself
    for (uint32 spellId : { 0u, 78u, 845u, 12294u, 7384u, 1680u, 50622u, 86346u, 76858u, 34428u, 12723u, 1464u })
    {
        CHECK(Warrior::SuddenDeathProcsFrom(spellId));
    }
}

TEST(WarriorSuddenDeath_TheCheckProcRowAnswersTrueForAnEventItTakesAndFalseForTheRest)
{
    SpellHandlerRegistry registry;
    Warrior::RegisterSuddenDeath(registry);
    BareCreature owner;
    HolderStorage storage;
    SpellAuraHolder& holder = EmptyHolder(storage);
    SpellRowStorage auraRow;
    SpellRowStorage eventRow;
    for (uint32 rank : RANKS)
    {
        // a white swing: let through, past the aura's class-mask test
        CheckProcContext swing(owner, NULL, SpellRow(auraRow, rank), AuraHandle(holder), NULL,
                               PROC_FLAG_SUCCESSFUL_MELEE_HIT, PROC_EX_NORMAL_HIT, 100);
        SpellHandlerOutcome<bool> const taken = registry.Dispatch<CheckProcHook>(rank, swing);
        CHECK(taken.IsReturn());
        CHECK(taken.GetValue());

        // Mortal Strike, Colossus Smash and Bladestorm's tick: let through; Heroic Throw, Execute, Slam's hit and
        // Retaliation's counterattack: dropped
        for (uint32 spellId : { 12294u, 86346u, 50622u, 57755u, 5308u, 50782u, 20240u })
        {
            SpellEntry const& event = SpellRow(eventRow, spellId);
            CheckProcContext ctx(owner, NULL, SpellRow(auraRow, rank), AuraHandle(holder), &event,
                                 PROC_FLAG_SUCCESSFUL_MELEE_SPELL_HIT, PROC_EX_NORMAL_HIT, 100);
            SpellHandlerOutcome<bool> const outcome = registry.Dispatch<CheckProcHook>(rank, ctx);
            CHECK(outcome.IsReturn());
            CHECK_EQ(outcome.GetValue(), Warrior::SuddenDeathProcsFrom(spellId));
        }
    }
}

TEST(WarriorSuddenDeath_TheProcEndsColossusSmashsCooldownInTheOwnersStoreAndTellsHisClient)
{
    SpellHandlerRegistry registry;
    Warrior::RegisterSuddenDeath(registry);
    StoreSpells();
    s_cuts.clear();

    // a Smash cast 5 s ago has 15 s left; the proc ends it and the client is told the cut, left with under a second
    SpellCooldownMgr cooldowns;
    cooldowns.AddSpellCooldown(Warrior::COLOSSUS_SMASH, 0, WorldClock::NowUnixMs() + 15 * 1000);
    CHECK(ProcGoesOn(registry, cooldowns, 29725, EFFECT_INDEX_0));
    CHECK_EQ(int64(StoredEnd(cooldowns, Warrior::COLOSSUS_SMASH)), int64(0));
    REQUIRE(s_cuts.size() == 1u);
    CHECK_EQ(s_cuts[0].spellId, Warrior::COLOSSUS_SMASH);
    CHECK_EQ(s_cuts[0].deltaMs, int32(-20000));

    // a Smash that is not on cooldown has nothing to cut
    CHECK(ProcGoesOn(registry, cooldowns, 29723, EFFECT_INDEX_0));
    CHECK_EQ(s_cuts.size(), std::size_t(1));

    // the first rank's row does the same
    int64 const later = WorldClock::NowUnixMs() + 12 * 1000;
    cooldowns.AddSpellCooldown(Warrior::COLOSSUS_SMASH, 0, later);
    CHECK(ProcGoesOn(registry, cooldowns, 29723, EFFECT_INDEX_0));
    CHECK_EQ(int64(StoredEnd(cooldowns, Warrior::COLOSSUS_SMASH)), int64(0));

    // another effect of the aura cuts nothing
    cooldowns.AddSpellCooldown(Warrior::COLOSSUS_SMASH, 0, later);
    CHECK(ProcGoesOn(registry, cooldowns, 29725, EFFECT_INDEX_1));
    CHECK_EQ(int64(StoredEnd(cooldowns, Warrior::COLOSSUS_SMASH)), int64(later));

    // with no Colossus Smash in the store there is no cut
    sSpellStore.SetEntry(Warrior::COLOSSUS_SMASH, NULL);
    CHECK(ProcGoesOn(registry, cooldowns, 29725, EFFECT_INDEX_0));
    CHECK_EQ(int64(StoredEnd(cooldowns, Warrior::COLOSSUS_SMASH)), int64(later));
    ForgetSpells();
}

TEST(WarriorSuddenDeath_TheKeptRageIsTheBetterRanksFirstEffectInTenths)
{
    StoreSpells();
    {
        BareCreature none;
        CHECK_EQ(Warrior::SuddenDeathKeptRage(none), int32(0));
    }
    {
        BareCreature first;
        HoldSelfCast(29723, first);
        CHECK_EQ(Warrior::SuddenDeathKeptRage(first), int32(50));
    }
    {
        BareCreature second;
        HoldSelfCast(29725, second);
        CHECK_EQ(Warrior::SuddenDeathKeptRage(second), int32(100));
    }
    {
        BareCreature both;
        HoldSelfCast(29723, both);
        HoldSelfCast(29725, both);
        CHECK_EQ(Warrior::SuddenDeathKeptRage(both), int32(100));
    }
    ForgetSpells();
}
