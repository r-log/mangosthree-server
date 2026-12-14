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

/// Tests of warrior/fury/Bloodsurge.cpp: the one check-proc row on the buff 46916 (in the game's table and the golden
/// too); that it leaves Slam's hit under the buff (50783) to the engine and refuses every other event (Slam's cast
/// 1464, the hit without the buff, both off-hand hits, a swing with no spell, Bloodthirst, Heroic Strike, Whirlwind);
/// and the buff's id. Scenario 1936 records the buff spent by the hit of Slam and kept through its cast end.

#include "TestHarness.h"
#include "SpellHandlerGolden.h"
#include "spells/warrior/WarriorTestHelpers.h"
#include "spells/classes/warrior/fury/Bloodsurge.h"
#include "spells/classes/warrior/fury/Slam.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/auras/SpellAuras.h"
#include "spells/data/SpellMgr.h"
#include "Creature.h"

#include <cstddef>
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

TEST(WarriorBloodsurge_TheFileHoldsOneCheckProcRowForTheBuffInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Warrior::RegisterBloodsurge(registry), uint32(1));
    CHECK_EQ(registry.Count(), std::size_t(1));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(CheckProcHook::Key), std::size_t(1));
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(registry.Find<CheckProcHook>(46916) != NULL);
    CHECK(game.Find<CheckProcHook>(46916) == registry.Find<CheckProcHook>(46916));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(CheckProcHook::Key), uint32(46916))));
    CHECK_EQ(Warrior::BLOODSURGE_BUFF, uint32(46916));

    // the talent's three ranks, which trigger the buff, hold no row of this file
    for (uint32 rank : { 46913u, 46914u, 46915u })
    {
        CHECK(registry.Find<CheckProcHook>(rank) == NULL);
    }
}

TEST(WarriorBloodsurge_OnlySlamsHitUnderTheBuffMaySpendTheCharge)
{
    CHECK(Warrior::BloodsurgeSpendsChargeFrom(50783));
    CHECK_EQ(Warrior::SLAM_HIT_BLOODSURGE, uint32(50783));

    // Slam's cast, its hit without the buff, both off-hand hits, no spell, Bloodthirst, Heroic Strike, Whirlwind, a
    // potion's spell, Battle Trance's buff
    for (uint32 spellId : { 1464u, 50782u, 81101u, 97992u, 0u, 23881u, 78u, 1680u, 2457u, 12964u })
    {
        CHECK(!Warrior::BloodsurgeSpendsChargeFrom(spellId));
    }
}

TEST(WarriorBloodsurge_TheCheckProcRowLeavesSlamsHitToTheEngineAndRefusesTheRest)
{
    SpellHandlerRegistry registry;
    Warrior::RegisterBloodsurge(registry);
    BareCreature owner;
    HolderStorage storage;
    SpellAuraHolder& holder = EmptyHolder(storage);
    SpellRowStorage auraRow;
    SpellRowStorage eventRow;

    // Slam's hit under the buff: Continue, the engine's own mask test decides
    {
        SpellEntry const& event = SpellRow(eventRow, 50783);
        CheckProcContext ctx(owner, NULL, SpellRow(auraRow, 46916), AuraHandle(holder), &event,
                             PROC_FLAG_SUCCESSFUL_MELEE_SPELL_HIT, PROC_EX_CAST_END, 0);
        SpellHandlerOutcome<bool> const outcome = registry.Dispatch<CheckProcHook>(46916, ctx);
        CHECK(outcome.IsContinue());
        CHECK(!outcome.IsReturn());
    }

    // Slam's cast (its cast end comes before the dummy that reads the buff), the hit without the buff, the off-hand
    // hits, another spell and a swing with no spell: Return(false), the charge is not spent
    for (uint32 spellId : { 1464u, 50782u, 81101u, 97992u, 23881u, 78u, 1680u, 0u })
    {
        SpellEntry const& event = SpellRow(eventRow, spellId);
        CheckProcContext ctx(owner, NULL, SpellRow(auraRow, 46916), AuraHandle(holder), spellId ? &event : NULL,
                             PROC_FLAG_SUCCESSFUL_MELEE_SPELL_HIT, PROC_EX_CAST_END, 0);
        SpellHandlerOutcome<bool> const outcome = registry.Dispatch<CheckProcHook>(46916, ctx);
        CHECK(outcome.IsReturn());
        CHECK(!outcome.GetValue());
    }
}
