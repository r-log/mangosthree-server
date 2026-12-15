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

/// Tests of warrior/protection/GagOrder.cpp: its two on-proc rows, one on each rank (12311, 12958), in the game's table
/// and the golden too, sharing one body; and the rows run on bare units: an event of no spell (a melee swing) and an
/// event with no victim fail the proc and cast nothing, and the cooldown cut (the second effect) is not the row's. The
/// silence's cast needs a live world: scenario 1962 records Pummel's and Heroic Throw's silence of 3 seconds, Heroic
/// Throw's cooldown and the rank 1 roll that fails.

#include "TestHarness.h"
#include "SpellHandlerGolden.h"
#include "spells/warrior/WarriorTestHelpers.h"
#include "spells/classes/warrior/protection/GagOrder.h"
#include "spells/SpellCooldownMgr.h"
#include "spells/SpellScriptHooks.h"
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
                m_auras.Holders().clear();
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

    // A holder's storage without its constructor, every byte 0.
    SpellAuraHolder& EmptyHolder(HolderStorage& storage)
    {
        for (unsigned char& byte : storage.bytes)
        {
            byte = 0;
        }
        return *reinterpret_cast<SpellAuraHolder*>(storage.bytes);
    }

    // The registry's answer to an event of rank `rank` on `warrior` at `victim`: effect `effect`, the proc flags
    // `procFlag`, and the spell `procSpell` (NULL for a swing).
    SpellHandlerOutcome<SpellAuraProcResult> Event(SpellHandlerRegistry const& registry, uint32 rank, Unit& warrior,
                                                   Unit* victim, SpellEffectIndex effect, uint32 procFlag,
                                                   SpellEntry const* procSpell)
    {
        SpellRowStorage row;
        HolderStorage storage;
        SpellCooldownMgr cooldowns;
        OnProcContext ctx(warrior, victim, SpellRow(row, rank), effect, AuraHandle(EmptyHolder(storage)), procSpell,
                          procFlag, PROC_EX_NORMAL_HIT, 100, 0, ObjectGuid(), 0, NULL, cooldowns);
        return registry.Dispatch<OnProcHook>(rank, ctx);
    }
}

TEST(WarriorGagOrder_TheFileHoldsAnOnProcRowOnEachRankInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Warrior::RegisterGagOrder(registry), uint32(2));
    CHECK_EQ(registry.Count(), std::size_t(2));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(OnProcHook::Key), std::size_t(2));
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    for (uint32 rank : { Warrior::GAG_ORDER_RANK_1, Warrior::GAG_ORDER_RANK_2 })
    {
        CHECK(registry.Find<OnProcHook>(rank) != NULL);
        CHECK(game.Find<OnProcHook>(rank) == registry.Find<OnProcHook>(rank));
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(OnProcHook::Key), rank)));
    }
    // the two ranks share one body, and the silence holds no row
    CHECK(registry.Find<OnProcHook>(Warrior::GAG_ORDER_RANK_1) == registry.Find<OnProcHook>(Warrior::GAG_ORDER_RANK_2));
    CHECK(registry.Find<OnProcHook>(Warrior::GAG_ORDER_SILENCE) == NULL);
}

TEST(WarriorGagOrder_TheRowFailsAnEventOfNoSpellOrNoVictimAndLeavesTheCooldownCutAlone)
{
    SpellHandlerRegistry registry;
    Warrior::RegisterGagOrder(registry);
    BareCreature warrior;
    BareCreature victim;
    SpellRowStorage procRow;
    SpellEntry const& pummel = SpellRow(procRow, 6552);

    for (uint32 rank : { Warrior::GAG_ORDER_RANK_1, Warrior::GAG_ORDER_RANK_2 })
    {
        // a melee swing carries no spell: the proc fails, nothing is cast
        SpellHandlerOutcome<SpellAuraProcResult> swing = Event(registry, rank, warrior, &victim, EFFECT_INDEX_0,
                                                               PROC_FLAG_SUCCESSFUL_MELEE_HIT, NULL);
        CHECK(swing.IsReturn());
        CHECK_EQ(int(swing.GetValue()), int(SPELL_AURA_PROC_FAILED));

        // a spell with no victim: the same
        SpellHandlerOutcome<SpellAuraProcResult> none = Event(registry, rank, warrior, NULL, EFFECT_INDEX_0,
                                                              PROC_FLAG_SUCCESSFUL_MELEE_SPELL_HIT, &pummel);
        CHECK(none.IsReturn());
        CHECK_EQ(int(none.GetValue()), int(SPELL_AURA_PROC_FAILED));

        // the cooldown cut (the second effect) and the third effect are not the row's
        for (SpellEffectIndex effect : { EFFECT_INDEX_1, EFFECT_INDEX_2 })
        {
            CHECK(Event(registry, rank, warrior, &victim, effect, PROC_FLAG_SUCCESSFUL_MELEE_SPELL_HIT,
                        &pummel).IsContinue());
        }
    }
    CHECK(warrior.GetSpellAuraHolderMap().empty());
    CHECK(victim.GetSpellAuraHolderMap().empty());
}

TEST(WarriorGagOrder_TheIdsAreTheClientsSpells)
{
    CHECK_EQ(Warrior::GAG_ORDER_RANK_1, uint32(12311));
    CHECK_EQ(Warrior::GAG_ORDER_RANK_2, uint32(12958));
    CHECK_EQ(Warrior::GAG_ORDER_SILENCE, uint32(18498));
}
