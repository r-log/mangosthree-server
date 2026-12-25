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

/// Tests of deathknight/blood/BoneShield.cpp: the check-proc row of 49222 (in the game's table and the golden too)
/// its refusals, which come before the holder's gate is touched, and the gate. A scenario judges the charges.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "spells/classes/deathknight/blood/BoneShield.h"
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

    // Whether the row keeps the holder for a hit of `damage` after absorbs from `victim`.
    bool Kept(Unit const& owner, Unit const* victim, uint32 damage)
    {
        SpellHandlerRegistry registry;
        DeathKnight::RegisterBoneShield(registry);
        HolderStorage holderStorage;
        SpellRowStorage auraRow;
        CheckProcContext ctx(owner, victim, SpellRow(auraRow, 49222), AuraHandle(EmptyHolder(holderStorage)), NULL,
                             PROC_FLAG_TAKEN_MELEE_HIT, PROC_EX_NORMAL_HIT, damage, 100);
        SpellHandlerOutcome<bool> const outcome = registry.Dispatch<CheckProcHook>(49222, ctx);
        CHECK(outcome.IsReturn());
        return outcome.GetValue();
    }
}

TEST(DeathKnightBoneShield_TheFileHoldsItsRowInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(DeathKnight::RegisterBoneShield(registry), uint32(1));
    CHECK_EQ(registry.Count(), std::size_t(1));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(registry.Find<CheckProcHook>(49222) != NULL);
    CHECK(game.Find<CheckProcHook>(49222) == registry.Find<CheckProcHook>(49222));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(CheckProcHook::Key), uint32(49222))));
}

TEST(DeathKnightBoneShield_NoChargeForHisOwnDamageAnAbsorbedHitOrNoOtherUnit)
{
    BareCreature owner;
    BareCreature other;
    CHECK(!Kept(owner, NULL, 100));
    CHECK(!Kept(owner, &owner, 100));
    CHECK(!Kept(owner, &other, 0));
}

TEST(DeathKnightBoneShield_OneHitTakesAChargeAndTheNextAtOnceNone)
{
    SpellHandlerRegistry registry;
    DeathKnight::RegisterBoneShield(registry);
    BareCreature owner;
    BareCreature other;
    HolderStorage holderStorage;
    SpellRowStorage auraRow;
    // both hits meet the same holder, whose word keeps the time of the last charge
    CheckProcContext ctx(owner, &other, SpellRow(auraRow, 49222), AuraHandle(EmptyHolder(holderStorage)), NULL,
                         PROC_FLAG_TAKEN_MELEE_HIT, PROC_EX_NORMAL_HIT, 1, 0);
    SpellHandlerOutcome<bool> const first = registry.Dispatch<CheckProcHook>(49222, ctx);
    CHECK(first.IsReturn());
    CHECK(first.GetValue());
    SpellHandlerOutcome<bool> const second = registry.Dispatch<CheckProcHook>(49222, ctx);
    CHECK(second.IsReturn());
    CHECK(!second.GetValue());
}
