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

/// Tests of warrior/fury/BattleTrance.cpp: the one check-proc row on the buff 12964 (in the game's table and the golden
/// too); the decision for each event (Slam's four hits never spend the charge, Slam's cast does not while Bloodsurge's
/// buff is on him and does otherwise, every other event is left to the engine); the row's body with and without the
/// Bloodsurge buff on the owner; and the buff's id. Scenario 1938 records the charge kept through a free Slam and spent
/// by a paid one.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "game/spells/classes/warrior/WarriorTestHelpers.h"
#include "spells/classes/warrior/fury/BattleTrance.h"
#include "spells/classes/warrior/fury/Bloodsurge.h"
#include "spells/classes/warrior/fury/Slam.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/auras/SpellAuras.h"
#include "spells/data/SpellMgr.h"
#include "entities/creature/Creature.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/CheckProcHook.h"
#include "entities/unit/UnitAuras.h"

#include <cstddef>
#include <utility>

namespace
{
    // A creature with its update fields allocated and no world, map, template or AI. The holders HoldAura put in the
    // holder map are the test's own storage and leave the map first.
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

            // Puts `holder` in the holder map under `spellId`, so UnitAuras::HasAura(spellId) finds it.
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

    // A Spell.dbc row with only its id, which the context names; it is not in the spell store.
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

    // A holder's storage without its constructor, every byte 0 (its caster guid is the empty one).
    SpellAuraHolder& EmptyHolder(HolderStorage& storage)
    {
        for (unsigned char& byte : storage.bytes)
        {
            byte = 0;
        }
        return *reinterpret_cast<SpellAuraHolder*>(storage.bytes);
    }
}

TEST(WarriorBattleTrance_TheFileHoldsOneCheckProcRowForTheBuffInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Warrior::RegisterBattleTrance(registry), uint32(1));
    CHECK_EQ(registry.Count(), std::size_t(1));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(CheckProcHook::Key), std::size_t(1));
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(registry.Find<CheckProcHook>(12964) != NULL);
    CHECK(game.Find<CheckProcHook>(12964) == registry.Find<CheckProcHook>(12964));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(CheckProcHook::Key), uint32(12964))));
    CHECK_EQ(Warrior::BATTLE_TRANCE_BUFF, uint32(12964));

    // the talent's ranks, which trigger the buff, hold no row of this file
    for (uint32 rank : { 12322u, 85741u, 85742u })
    {
        CHECK(registry.Find<CheckProcHook>(rank) == NULL);
    }
}

TEST(WarriorBattleTrance_SlamsHitsNeverSpendTheChargeAndItsCastOnlyWhenPaidFor)
{
    // the four hits cost nothing, whether Bloodsurge's buff is on him or not
    for (uint32 hit : { 50782u, 50783u, 81101u, 97992u })
    {
        CHECK(!Warrior::BattleTranceSpendsFrom(hit, false));
        CHECK(!Warrior::BattleTranceSpendsFrom(hit, true));
    }
    CHECK_EQ(Warrior::SLAM_HIT, uint32(50782));
    CHECK_EQ(Warrior::SLAM_HIT_BLOODSURGE, uint32(50783));
    CHECK_EQ(Warrior::SLAM_OFF_HIT, uint32(81101));
    CHECK_EQ(Warrior::SLAM_OFF_HIT_BLOODSURGE, uint32(97992));

    // Slam's cast: free by Bloodsurge, no; paid for, yes
    CHECK(!Warrior::BattleTranceSpendsFrom(1464, true));
    CHECK(Warrior::BattleTranceSpendsFrom(1464, false));

    // every other event is the engine's, whatever Bloodsurge's flag says: Heroic Strike, Mortal Strike, Whirlwind,
    // Bloodthirst, a swing with no spell
    for (uint32 spellId : { 78u, 12294u, 1680u, 23881u, 0u })
    {
        CHECK(Warrior::BattleTranceSpendsFrom(spellId, false));
        CHECK(Warrior::BattleTranceSpendsFrom(spellId, true));
    }
}

TEST(WarriorBattleTrance_TheCheckProcRowReadsBloodsurgesBuffOnTheOwnerForSlamsCast)
{
    SpellHandlerRegistry registry;
    Warrior::RegisterBattleTrance(registry);
    BareCreature plain;
    BareCreature surging;
    HolderStorage buff;
    surging.HoldAura(Warrior::BLOODSURGE_BUFF, EmptyHolder(buff));
    HolderStorage storage;
    SpellAuraHolder& holder = EmptyHolder(storage);
    SpellRowStorage auraRow;
    SpellRowStorage eventRow;

    // Slam's cast with no buff on the owner: it was paid for, Continue (the engine's mask test spends the charge)
    {
        SpellEntry const& event = SpellRow(eventRow, 1464);
        CheckProcContext ctx(plain, NULL, SpellRow(auraRow, 12964), AuraHandle(holder), &event,
                             PROC_FLAG_SUCCESSFUL_MELEE_SPELL_HIT, PROC_EX_CAST_END, 0);
        SpellHandlerOutcome<bool> const outcome = registry.Dispatch<CheckProcHook>(12964, ctx);
        CHECK(outcome.IsContinue());
        CHECK(!outcome.IsReturn());
    }

    // Slam's cast with Bloodsurge's buff on the owner: it was made free, Return(false)
    {
        SpellEntry const& event = SpellRow(eventRow, 1464);
        CheckProcContext ctx(surging, NULL, SpellRow(auraRow, 12964), AuraHandle(holder), &event,
                             PROC_FLAG_SUCCESSFUL_MELEE_SPELL_HIT, PROC_EX_CAST_END, 0);
        SpellHandlerOutcome<bool> const outcome = registry.Dispatch<CheckProcHook>(12964, ctx);
        CHECK(outcome.IsReturn());
        CHECK(!outcome.GetValue());
    }

    // The four hits, on either owner: Return(false)
    for (BareCreature* owner : { &plain, &surging })
    {
        for (uint32 hit : { 50782u, 50783u, 81101u, 97992u })
        {
            SpellEntry const& event = SpellRow(eventRow, hit);
            CheckProcContext ctx(*owner, NULL, SpellRow(auraRow, 12964), AuraHandle(holder), &event,
                                 PROC_FLAG_SUCCESSFUL_MELEE_SPELL_HIT, PROC_EX_CAST_END, 0);
            SpellHandlerOutcome<bool> const outcome = registry.Dispatch<CheckProcHook>(12964, ctx);
            CHECK(outcome.IsReturn());
            CHECK(!outcome.GetValue());
        }
    }

    // Heroic Strike, Mortal Strike, Whirlwind, Bloodthirst and a swing with no spell, on either owner: Continue, as the
    // row only narrows the engine's own test
    for (BareCreature* owner : { &plain, &surging })
    {
        for (uint32 spellId : { 78u, 12294u, 1680u, 23881u, 0u })
        {
            SpellEntry const& event = SpellRow(eventRow, spellId);
            CheckProcContext ctx(*owner, NULL, SpellRow(auraRow, 12964), AuraHandle(holder), spellId ? &event : NULL,
                                 PROC_FLAG_SUCCESSFUL_MELEE_SPELL_HIT, PROC_EX_CAST_END, 0);
            SpellHandlerOutcome<bool> const outcome = registry.Dispatch<CheckProcHook>(12964, ctx);
            CHECK(outcome.IsContinue());
            CHECK(!outcome.IsReturn());
        }
    }
}
