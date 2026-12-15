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

/// Tests of deathknight/blood/ScentOfBlood.cpp: the one on-proc row it registers on the buff 50421 (in the game's
/// table and the golden too), the stacks the buff keeps after a proc, and the row's answer. The proc casts the energize
/// 50422, which needs a map, and takes a stack off the buff; the spell store of these tests holds neither spell, so a
/// proc on a bare creature ends at the store check of the cast and reaches the row's own answer, OK, with no holder to
/// take a stack off. Scenarios of the death knight's campaign judge the energize and the stack; the row is the arm of
/// UnitAuraProcHandler.cpp that Scent of Blood held, moved.

#include "TestHarness.h"
#include "SpellHandlerGolden.h"
#include "spells/classes/deathknight/blood/ScentOfBlood.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/data/SpellMgr.h"
#include "spells/auras/SpellAuras.h"
#include "spells/SpellCooldownMgr.h"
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

TEST(DeathKnightScentOfBlood_TheFileHoldsOneOnProcRowForTheBuffInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(DeathKnight::RegisterScentOfBlood(registry), uint32(1));
    CHECK_EQ(registry.Count(), std::size_t(1));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(OnProcHook::Key), std::size_t(1));
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(registry.Find<OnProcHook>(50421) != NULL);
    CHECK(game.Find<OnProcHook>(50421) == registry.Find<OnProcHook>(50421));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(OnProcHook::Key), uint32(50421))));
    CHECK_EQ(DeathKnight::SCENT_OF_BLOOD_BUFF, uint32(50421));
    CHECK_EQ(DeathKnight::SCENT_OF_BLOOD_POWER, uint32(50422));

    // the talent's three ranks (49004, 49508, 49509) and the energize hold no row of this file
    for (uint32 spellId : { 49004u, 49508u, 49509u, 50422u })
    {
        CHECK(registry.Find<OnProcHook>(spellId) == NULL);
    }
}

TEST(DeathKnightScentOfBlood_AProcTakesOneStackOffAndTheLastOneEndsTheBuff)
{
    CHECK_EQ(DeathKnight::ScentOfBloodSpends(3), uint32(2));
    CHECK_EQ(DeathKnight::ScentOfBloodSpends(2), uint32(1));
    CHECK_EQ(DeathKnight::ScentOfBloodSpends(1), uint32(0));
    CHECK_EQ(DeathKnight::ScentOfBloodSpends(0), uint32(0));
}

TEST(DeathKnightScentOfBlood_TheRowAnswersTheProcItself)
{
    SpellHandlerRegistry registry;
    DeathKnight::RegisterScentOfBlood(registry);
    BareCreature owner;
    HolderStorage holderStorage;
    SpellRowStorage auraRow;
    SpellCooldownMgr cooldowns;

    // The proc of the buff's effect: the row answers it, so the engine's trigger handler never runs on the spell 1206
    // that the client data lacks. The cast of 50422 ends at the store check, which holds no such spell.
    OnProcContext ctx(owner, NULL, SpellRow(auraRow, 50421), EFFECT_INDEX_0, AuraHandle(EmptyHolder(holderStorage)),
                      NULL, PROC_FLAG_SUCCESSFUL_MELEE_HIT, PROC_EX_NORMAL_HIT, 100, 0, ObjectGuid(), 0, NULL,
                      cooldowns);
    SpellHandlerOutcome<SpellAuraProcResult> const outcome = registry.Dispatch<OnProcHook>(50421, ctx);
    CHECK(outcome.IsReturn());
    CHECK(outcome.GetValue() == SPELL_AURA_PROC_OK);
    CHECK(owner.GetSpellAuraHolderMap().empty());
}
