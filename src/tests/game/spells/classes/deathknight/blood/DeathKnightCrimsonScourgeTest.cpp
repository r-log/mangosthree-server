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

/// Tests of deathknight/blood/CrimsonScourge.cpp: the check-proc rows of 81135 and 81136 (in the game's table and the
/// golden too) and their refusals. A landed attack on a target with his own Blood Plague needs a held aura on the
/// target; a scenario judges it.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "spells/classes/deathknight/blood/CrimsonScourge.h"
#include "data/dbc/DBCStructure.h"
#include "entities/creature/Creature.h"
#include "spells/auras/SpellAuras.h"
#include "spells/data/SpellMgr.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/CheckProcHook.h"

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

    // A Spell.dbc row with only its id; it is not in the spell store.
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

    // Whether the row of 81136 keeps the holder for an event against `victim`.
    bool Kept(Unit const& owner, Unit const* victim, uint32 procFlag, uint32 procEx, uint32 damage)
    {
        SpellHandlerRegistry registry;
        DeathKnight::RegisterCrimsonScourge(registry);
        HolderStorage holderStorage;
        SpellRowStorage auraRow;
        CheckProcContext ctx(owner, victim, SpellRow(auraRow, 81136), AuraHandle(EmptyHolder(holderStorage)), NULL,
                             procFlag, procEx, damage);
        SpellHandlerOutcome<bool> const outcome = registry.Dispatch<CheckProcHook>(81136, ctx);
        CHECK(outcome.IsReturn());
        return outcome.GetValue();
    }
}

TEST(DeathKnightCrimsonScourge_TheFileHoldsItsRowsInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(DeathKnight::RegisterCrimsonScourge(registry), uint32(2));
    CHECK_EQ(registry.Count(), std::size_t(2));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    for (uint32 rank : { 81135u, 81136u })
    {
        CHECK(registry.Find<CheckProcHook>(rank) != NULL);
        CHECK(game.Find<CheckProcHook>(rank) == registry.Find<CheckProcHook>(rank));
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(CheckProcHook::Key), rank)));
    }
}

TEST(DeathKnightCrimsonScourge_OnlyALandedAttackOnHisOwnBloodPlague)
{
    BareCreature owner;
    BareCreature target;
    // no other unit, a cast's end, a dodge, and a landed swing at a target without the disease
    CHECK(!Kept(owner, NULL, PROC_FLAG_SUCCESSFUL_MELEE_HIT, PROC_EX_NORMAL_HIT, 100));
    CHECK(!Kept(owner, &target, PROC_FLAG_SUCCESSFUL_MELEE_SPELL_HIT, PROC_EX_CAST_END, 0));
    CHECK(!Kept(owner, &target, PROC_FLAG_SUCCESSFUL_MELEE_HIT, PROC_EX_DODGE, 0));
    CHECK(!Kept(owner, &target, PROC_FLAG_SUCCESSFUL_MELEE_HIT, PROC_EX_NORMAL_HIT, 100));
}
