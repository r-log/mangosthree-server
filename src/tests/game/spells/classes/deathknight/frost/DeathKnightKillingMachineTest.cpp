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

/// Tests of deathknight/frost/KillingMachine.cpp: the rows it registers, in the game's table and the golden too, the
/// buff's check-proc answers, and the runic power an avoided cost keeps. The scenarios 2292 and 2293 judge the rest.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "spells/classes/deathknight/frost/KillingMachine.h"
#include "combat/Rage.h"
#include "data/dbc/DBCStructure.h"
#include "entities/creature/Creature.h"
#include "spells/auras/SpellAuras.h"
#include "spells/data/SpellMgr.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/OnProcHook.h"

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

    // A Spell.dbc row with only its id and its AttributesExC.
    SpellEntry const& SpellRow(SpellRowStorage& storage, uint32 spellId, uint32 attributesExC = 0)
    {
        for (unsigned char& byte : storage.bytes)
        {
            byte = 0;
        }
        SpellEntry* row = reinterpret_cast<SpellEntry*>(storage.bytes);
        row->ID = spellId;
        row->AttributesExC = attributesExC;
        return *row;
    }

    // What the buff's check-proc row answers the cast end of `procSpell`: 1 kept, 0 dropped, -1 left to the engine.
    int Answer(SpellHandlerRegistry const& registry, uint32 procSpell, uint32 attributesExC)
    {
        BareCreature owner;
        HolderStorage holderStorage;
        for (unsigned char& byte : holderStorage.bytes)
        {
            byte = 0;
        }
        SpellRowStorage auraRow;
        SpellRowStorage procRow;
        CheckProcContext ctx(owner, NULL, SpellRow(auraRow, 51124),
                             AuraHandle(*reinterpret_cast<SpellAuraHolder*>(holderStorage.bytes)),
                             &SpellRow(procRow, procSpell, attributesExC), PROC_FLAG_SUCCESSFUL_MELEE_SPELL_HIT,
                             PROC_EX_CAST_END, 0);
        SpellHandlerOutcome<bool> const outcome = registry.Dispatch<CheckProcHook>(51124, ctx);
        return outcome.IsReturn() ? (outcome.GetValue() ? 1 : 0) : -1;
    }
}

TEST(DeathKnightKillingMachine_TheFileHoldsItsRowsInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(DeathKnight::RegisterKillingMachine(registry), uint32(2));
    CHECK_EQ(registry.Count(), std::size_t(2));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(registry.Find<CheckProcHook>(51124) != NULL);
    CHECK(game.Find<CheckProcHook>(51124) == registry.Find<CheckProcHook>(51124));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(CheckProcHook::Key), uint32(51124))));
    CHECK(registry.Find<OnProcHook>(51124) != NULL);
    CHECK(game.Find<OnProcHook>(51124) == registry.Find<OnProcHook>(51124));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(OnProcHook::Key), uint32(51124))));
}

TEST(DeathKnightKillingMachine_AnOffHandStrikeDoesNotTakeTheBuff)
{
    SpellHandlerRegistry registry;
    DeathKnight::RegisterKillingMachine(registry);
    CHECK_EQ(Answer(registry, 49020, 0), -1);
    CHECK_EQ(Answer(registry, 66198, SPELL_ATTR_EX3_REQ_OFFHAND), 0);
}

TEST(DeathKnightKillingMachine_AnAvoidedRunicPowerCostKeepsATenth)
{
    CHECK_EQ(Combat::RunicPowerSpentOnAvoidedCost(400), uint32(40));
    CHECK_EQ(Combat::RunicPowerSpentOnAvoidedCost(320), uint32(32));
    CHECK_EQ(Combat::RunicPowerSpentOnAvoidedCost(300), uint32(30));
    CHECK_EQ(Combat::RunicPowerSpentOnAvoidedCost(0), uint32(0));
}
