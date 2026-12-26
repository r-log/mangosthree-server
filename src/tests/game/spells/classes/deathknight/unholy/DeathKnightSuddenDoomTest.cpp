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

/// Tests of deathknight/unholy/SuddenDoom.cpp: the check-proc and on-proc rows of the three ranks (in the game's table
/// and the golden too), which events the check refuses, and the on-proc row without tier 13's two pieces.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "data/dbc/DBCStructure.h"
#include "spells/classes/deathknight/unholy/SuddenDoom.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/data/SpellMgr.h"
#include "spells/auras/SpellAuras.h"
#include "entities/creature/Creature.h"
#include "spells/SpellCooldownMgr.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/OnProcHook.h"

#include <cstddef>
#include <utility>

namespace
{
    uint32 const kRanks[3] = { 49018, 49529, 49530 };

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

TEST(DeathKnightSuddenDoom_TheFileHoldsACheckProcAndAnOnProcRowForEachRankInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(DeathKnight::RegisterSuddenDoom(registry), uint32(6));
    CHECK_EQ(registry.Count(), std::size_t(6));
    CHECK_EQ(registry.CountAt(CheckProcHook::Key), std::size_t(3));
    CHECK_EQ(registry.CountAt(OnProcHook::Key), std::size_t(3));
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    for (uint32 rank : kRanks)
    {
        CHECK(game.Find<CheckProcHook>(rank) == registry.Find<CheckProcHook>(rank));
        CHECK(game.Find<OnProcHook>(rank) == registry.Find<OnProcHook>(rank));
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(CheckProcHook::Key), rank)));
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(OnProcHook::Key), rank)));
    }
}

TEST(DeathKnightSuddenDoom_OnlyAWhiteSwingOfTheMainHandIsLetThrough)
{
    SpellHandlerRegistry registry;
    DeathKnight::RegisterSuddenDoom(registry);
    BareCreature owner;
    HolderStorage holderStorage;
    SpellRowStorage auraStorage;
    SpellRowStorage strikeStorage;
    SpellEntry const& strike = SpellRow(strikeStorage, 45462);
    uint32 const offHand = PROC_FLAG_SUCCESSFUL_MELEE_HIT | PROC_FLAG_SUCCESSFUL_OFFHAND_HIT;

    for (uint32 rank : kRanks)
    {
        SpellEntry const& held = SpellRow(auraStorage, rank);
        CheckProcContext main(owner, NULL, held, AuraHandle(EmptyHolder(holderStorage)), NULL,
                              PROC_FLAG_SUCCESSFUL_MELEE_HIT, PROC_EX_NORMAL_HIT, 100);
        CHECK(registry.Dispatch<CheckProcHook>(rank, main).IsContinue());

        CheckProcContext off(owner, NULL, held, AuraHandle(EmptyHolder(holderStorage)), NULL, offHand,
                             PROC_EX_NORMAL_HIT, 100);
        SpellHandlerOutcome<bool> const offOutcome = registry.Dispatch<CheckProcHook>(rank, off);
        CHECK(offOutcome.IsReturn());
        CHECK(!offOutcome.GetValue());

        CheckProcContext spell(owner, NULL, held, AuraHandle(EmptyHolder(holderStorage)), &strike,
                               PROC_FLAG_SUCCESSFUL_MELEE_SPELL_HIT, PROC_EX_NORMAL_HIT, 100);
        SpellHandlerOutcome<bool> const spellOutcome = registry.Dispatch<CheckProcHook>(rank, spell);
        CHECK(spellOutcome.IsReturn());
        CHECK(!spellOutcome.GetValue());
    }
}

TEST(DeathKnightSuddenDoom_WithoutTheSetBonusTheEngineCastsTheBuff)
{
    SpellHandlerRegistry registry;
    DeathKnight::RegisterSuddenDoom(registry);
    BareCreature owner;
    HolderStorage holderStorage;
    SpellRowStorage auraStorage;
    SpellCooldownMgr cooldowns;

    for (uint32 rank : kRanks)
    {
        OnProcContext ctx(owner, NULL, SpellRow(auraStorage, rank), EFFECT_INDEX_0,
                          AuraHandle(EmptyHolder(holderStorage)), NULL, PROC_FLAG_SUCCESSFUL_MELEE_HIT,
                          PROC_EX_NORMAL_HIT, 100, 0, ObjectGuid(), 0, NULL, cooldowns);
        CHECK(registry.Dispatch<OnProcHook>(rank, ctx).IsContinue());
    }
}
