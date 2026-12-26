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

/// Tests of deathknight/unholy/UnholyBlight.cpp: the check-proc and on-proc rows it registers on the talent 49194 (in
/// the game's table and the golden too), a tick's amount, and the events the check-proc row refuses or lets through.
/// The cast of 50536 needs the client data and a map: the scenario deathknight-unholy-blight judges it.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "spells/classes/deathknight/unholy/UnholyBlight.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/auras/SpellAuras.h"
#include "spells/data/SpellMgr.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/OnProcHook.h"
#include "entities/creature/Creature.h"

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

    // A holder's storage without its constructor, every byte 0: it has no aura and is only named by the context.
    SpellAuraHolder& EmptyHolder(HolderStorage& storage)
    {
        for (unsigned char& byte : storage.bytes)
        {
            byte = 0;
        }
        return *reinterpret_cast<SpellAuraHolder*>(storage.bytes);
    }

    // What the check-proc row answers for an event of the spell `procSpell` with `damage` and `absorbed`.
    bool Accepts(uint32 procSpell, Unit const* victim, uint32 damage, uint32 absorbed)
    {
        SpellHandlerRegistry registry;
        DeathKnight::RegisterUnholyBlight(registry);
        BareCreature owner;
        HolderStorage holderStorage;
        SpellRowStorage auraRow;
        SpellRowStorage eventRow;
        CheckProcContext ctx(owner, victim, SpellRow(auraRow, 49194), AuraHandle(EmptyHolder(holderStorage)),
                             &SpellRow(eventRow, procSpell), PROC_FLAG_SUCCESSFUL_NEGATIVE_SPELL_HIT,
                             PROC_EX_NORMAL_HIT, damage, absorbed);
        SpellHandlerOutcome<bool> const outcome = registry.Dispatch<CheckProcHook>(49194, ctx);
        return outcome.IsReturn() && outcome.GetValue();
    }
}

TEST(DeathKnightUnholyBlight_TheFileHoldsItsRowsInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(DeathKnight::RegisterUnholyBlight(registry), uint32(2));
    CHECK_EQ(registry.Count(), std::size_t(2));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(game.Find<CheckProcHook>(49194) == registry.Find<CheckProcHook>(49194));
    CHECK(game.Find<OnProcHook>(49194) == registry.Find<OnProcHook>(49194));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(CheckProcHook::Key), uint32(49194))));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(OnProcHook::Key), uint32(49194))));
}

TEST(DeathKnightUnholyBlight_ATickIsATenthOfTheCoilOverTenTicks)
{
    CHECK_EQ(DeathKnight::UnholyBlightTick(4177, 10, 10), 42);
    CHECK_EQ(DeathKnight::UnholyBlightTick(4149, 10, 10), 41);
    CHECK_EQ(DeathKnight::UnholyBlightTick(0, 10, 10), 0);
    CHECK_EQ(DeathKnight::UnholyBlightTick(4177, 10, 0), 0);
}

TEST(DeathKnightUnholyBlight_OnlyACoilThatDamagedStartsIt)
{
    BareCreature victim;
    CHECK(Accepts(47632, &victim, 1000, 0));
    CHECK(Accepts(47632, &victim, 0, 1000));
    CHECK(!Accepts(47632, &victim, 0, 0));
    CHECK(!Accepts(47632, NULL, 1000, 0));
    CHECK(!Accepts(47633, &victim, 1000, 0));
    CHECK(!Accepts(47541, &victim, 1000, 0));
}
