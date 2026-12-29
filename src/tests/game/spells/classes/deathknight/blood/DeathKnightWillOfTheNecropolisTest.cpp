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

/// Tests of deathknight/blood/WillOfTheNecropolis.cpp: the six rows it registers on the talent's three ranks (in the
/// game's table and the golden too) and the check-proc's refusal. The damage-taken body needs a unit on a map and is
/// the harness scenarios' to prove.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "spells/classes/deathknight/blood/WillOfTheNecropolis.h"
#include "spells/SpellCooldownMgr.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/data/SpellMgr.h"
#include "spells/auras/SpellAuras.h"
#include "entities/creature/Creature.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/DamageTakenHook.h"

#include <cstddef>
#include <ctime>
#include <functional>
#include <utility>

namespace
{
    // A creature with its update fields allocated and no world, map, template or AI.
    class BareCreature : public Creature
    {
        public:
            BareCreature()
            {
                _InitValues();
            }

            ~BareCreature()
            {
                delete[] m_uint32Values;
                m_uint32Values = NULL;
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

    // A holder's storage without its constructor, every byte 0: it has no aura and is only named by the context.
    SpellAuraHolder& EmptyHolder(HolderStorage& storage)
    {
        for (unsigned char& byte : storage.bytes)
        {
            byte = 0;
        }
        return *reinterpret_cast<SpellAuraHolder*>(storage.bytes);
    }
}

TEST(DeathKnightWillOfTheNecropolis_TheFileHoldsBothRowsForEveryRankInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(DeathKnight::RegisterWillOfTheNecropolis(registry), uint32(6));
    CHECK_EQ(registry.Count(), std::size_t(6));
    CHECK_EQ(registry.CountAt(CheckProcHook::Key), std::size_t(3));
    CHECK_EQ(registry.CountAt(DamageTakenHook::Key), std::size_t(3));
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    for (uint32 rank : { 52284u, 81163u, 81164u })
    {
        CHECK(registry.Find<CheckProcHook>(rank) != NULL);
        CHECK(game.Find<CheckProcHook>(rank) == registry.Find<CheckProcHook>(rank));
        CHECK(registry.Find<DamageTakenHook>(rank) != NULL);
        CHECK(game.Find<DamageTakenHook>(rank) == registry.Find<DamageTakenHook>(rank));
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(CheckProcHook::Key), rank)));
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(DamageTakenHook::Key), rank)));
    }
}

TEST(DeathKnightWillOfTheNecropolis_TheClientsOwnProcIsRefused)
{
    SpellHandlerRegistry registry;
    DeathKnight::RegisterWillOfTheNecropolis(registry);
    BareCreature owner;
    HolderStorage holderStorage;
    SpellRowStorage auraRow;

    for (uint32 rank : { 52284u, 81163u, 81164u })
    {
        CheckProcContext ctx(owner, NULL, SpellRow(auraRow, rank), AuraHandle(EmptyHolder(holderStorage)), NULL,
                             PROC_FLAG_TAKEN_MELEE_HIT, PROC_EX_NORMAL_HIT, 100);
        SpellHandlerOutcome<bool> const outcome = registry.Dispatch<CheckProcHook>(rank, ctx);
        CHECK(outcome.IsReturn());
        CHECK(!outcome.GetValue());
    }
}

TEST(DeathKnight_StartsOnceEvery_TheCooldownStoreHoldsTheGate)
{
    SpellCooldownMgr store;
    uint32 started = 0;
    std::function<void()> const start = [&started]()
    {
        ++started;
    };
    int64 const now = 1000000;

    CHECK(DeathKnight::StartsOnceEvery(store, 81162, now, 45, start));
    CHECK(store.HasSpellCooldown(81162, now));
    CHECK(!DeathKnight::StartsOnceEvery(store, 81162, now + 44999, 45, start));
    CHECK_EQ(started, 1u);
    // another spell's gate is its own
    CHECK(DeathKnight::StartsOnceEvery(store, 105582, now + 44999, 45, start));
    CHECK(DeathKnight::StartsOnceEvery(store, 81162, now + 45000, 45, start));
    CHECK_EQ(started, 3u);
}

TEST(DeathKnight_StartsOnceEvery_WritesTheCooldownAfterTheStart)
{
    // a triggered cast is refused under its own cooldown, so the start must find none
    SpellCooldownMgr store;
    bool cooling = true;
    DeathKnight::StartsOnceEvery(store, 81162, 1000000, 45, [&store, &cooling]()
    {
        cooling = store.HasSpellCooldown(81162, 1000000);
    });
    CHECK(!cooling);
}
