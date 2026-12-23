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

/// Tests of warrior/protection/BastionOfDefense.cpp: its two check-proc rows, one on each rank (29593, 29594), in the
/// game's table and the golden too, sharing one body; and the rows run on a bare unit, which they refuse while it holds
/// Enraged Regeneration (55694) and let through with Continue otherwise, whatever the event. Scenario 1963 records the
/// enrage after a dodge, with and without Enraged Regeneration, and the critical hit chance the passive takes off.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "game/spells/classes/warrior/WarriorTestHelpers.h"
#include "spells/classes/warrior/protection/BastionOfDefense.h"
#include "spells/classes/warrior/fury/EnragedRegeneration.h"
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

            // Puts `holder` in the holder map under `spellId`.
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

    // A holder's storage without its constructor, every byte 0.
    SpellAuraHolder& EmptyHolder(HolderStorage& storage)
    {
        for (unsigned char& byte : storage.bytes)
        {
            byte = 0;
        }
        return *reinterpret_cast<SpellAuraHolder*>(storage.bytes);
    }

    uint32 const RANKS[] = { Warrior::BASTION_OF_DEFENSE_RANK_1, Warrior::BASTION_OF_DEFENSE_RANK_2 };
}

TEST(WarriorBastionOfDefense_TheFileHoldsOneCheckProcRowOnEachRankInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Warrior::RegisterBastionOfDefense(registry), uint32(2));
    CHECK_EQ(registry.Count(), std::size_t(2));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(CheckProcHook::Key), std::size_t(2));
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    for (uint32 rank : RANKS)
    {
        CHECK(registry.Find<CheckProcHook>(rank) != NULL);
        CHECK(game.Find<CheckProcHook>(rank) == registry.Find<CheckProcHook>(rank));
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(CheckProcHook::Key), rank)));
    }
    // the two ranks share one body, and the enrage buffs hold no row
    CHECK(registry.Find<CheckProcHook>(RANKS[0]) == registry.Find<CheckProcHook>(RANKS[1]));
    CHECK(registry.Find<CheckProcHook>(Warrior::BASTION_ENRAGE_RANK_1) == NULL);
    CHECK(registry.Find<CheckProcHook>(Warrior::BASTION_ENRAGE_RANK_2) == NULL);
}

TEST(WarriorBastionOfDefense_TheRowsRefuseTheEventWhileEnragedRegenerationIsHeldAndContinueOtherwise)
{
    SpellHandlerRegistry registry;
    Warrior::RegisterBastionOfDefense(registry);
    BareCreature owner;
    SpellRowStorage talentRow;
    HolderStorage holderStorage;
    HolderStorage regeneration;
    SpellAuraHolder& holder = EmptyHolder(holderStorage);
    uint32 const flags = PROC_FLAG_TAKEN_MELEE_HIT;

    // Enraged Regeneration not held: Continue, so the row's hit kinds and the chance still decide
    CHECK(!Warrior::NewEnrageBlocked(owner));
    for (uint32 rank : RANKS)
    {
        CheckProcContext ctx(owner, NULL, SpellRow(talentRow, rank), AuraHandle(holder), NULL, flags,
                             PROC_EX_DODGE, 5000);
        SpellHandlerOutcome<bool> const outcome = registry.Dispatch<CheckProcHook>(rank, ctx);
        CHECK(outcome.IsContinue());
        CHECK(!outcome.IsReturn());
    }

    // Enraged Regeneration held: refused at both ranks, for a dodge, a parry and a block alike
    owner.HoldAura(Warrior::ENRAGED_REGENERATION, EmptyHolder(regeneration));
    CHECK(Warrior::NewEnrageBlocked(owner));
    for (uint32 rank : RANKS)
    {
        for (uint32 procEx : { uint32(PROC_EX_DODGE), uint32(PROC_EX_PARRY), uint32(PROC_EX_BLOCK) })
        {
            CheckProcContext ctx(owner, NULL, SpellRow(talentRow, rank), AuraHandle(holder), NULL, flags, procEx, 5000);
            SpellHandlerOutcome<bool> const outcome = registry.Dispatch<CheckProcHook>(rank, ctx);
            CHECK(outcome.IsReturn());
            CHECK(!outcome.GetValue());
        }
    }
}

TEST(WarriorBastionOfDefense_TheIdsAreTheClientsSpells)
{
    CHECK_EQ(Warrior::BASTION_OF_DEFENSE_RANK_1, uint32(29593));
    CHECK_EQ(Warrior::BASTION_OF_DEFENSE_RANK_2, uint32(29594));
    CHECK_EQ(Warrior::BASTION_ENRAGE_RANK_1, uint32(57514));
    CHECK_EQ(Warrior::BASTION_ENRAGE_RANK_2, uint32(57516));
}
