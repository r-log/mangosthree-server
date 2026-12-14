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

/// Tests of warrior/arms/Juggernaut.cpp: the one check-proc row on the charged modifier 65156 (in the game's table and
/// the golden too); that it refuses an event of Slam's cast (1464) and leaves every other event, Mortal Strike's,
/// Slam's hit's and a swing's, to the engine; and the three spell ids Charge's row names. Scenario 1897 records the
/// charge kept through Slam's cast end, spent by its hit, and spent by Mortal Strike.

#include "TestHarness.h"
#include "SpellHandlerGolden.h"
#include "spells/warrior/WarriorTestHelpers.h"
#include "spells/classes/warrior/arms/Juggernaut.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/auras/SpellAuras.h"
#include "spells/SpellCooldownMgr.h"
#include "spells/data/SpellMgr.h"
#include "Creature.h"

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
                m_auras.Holders().clear();
                delete[] m_uint32Values;
                m_uint32Values = NULL;
            }

            // Puts `holder` in the holder map under `spellId`.
            void HoldAura(uint32 spellId, SpellAuraHolder& holder)
            {
                m_auras.AddHolder(spellId, &holder);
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

TEST(WarriorJuggernaut_TheFileHoldsOneCheckProcRowForTheChargedModifierInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Warrior::RegisterJuggernaut(registry), uint32(1));
    CHECK_EQ(registry.Count(), std::size_t(1));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(CheckProcHook::Key), std::size_t(1));
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(registry.Find<CheckProcHook>(65156) != NULL);
    CHECK(game.Find<CheckProcHook>(65156) == registry.Find<CheckProcHook>(65156));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(CheckProcHook::Key), uint32(65156))));
    CHECK_EQ(Warrior::JUGGERNAUT, uint32(64976));
    CHECK_EQ(Warrior::JUGGERNAUT_COOLDOWN, uint32(96216));
    CHECK_EQ(Warrior::JUGGERNAUT_CHARGE, uint32(65156));

    // the talent and the shared cooldown's spell hold no row of this file
    CHECK(registry.Find<CheckProcHook>(64976) == NULL);
    CHECK(registry.Find<CheckProcHook>(96216) == NULL);
}

TEST(WarriorJuggernaut_OnlySlamsCastIsKeptFromTheCharge)
{
    CHECK(Warrior::JuggernautKeepsChargeFrom(1464));
    for (uint32 spellId : { 0u, 50782u, 12294u, 100u, 20252u, 78u, 86346u })
    {
        CHECK(!Warrior::JuggernautKeepsChargeFrom(spellId));
    }
}

TEST(WarriorJuggernaut_TheCheckProcRowRefusesSlamsCastAndLeavesTheRestToTheEngine)
{
    SpellHandlerRegistry registry;
    Warrior::RegisterJuggernaut(registry);
    BareCreature owner;
    HolderStorage storage;
    SpellAuraHolder& holder = EmptyHolder(storage);
    SpellRowStorage auraRow;
    SpellRowStorage eventRow;

    // Slam's cast: Return(false), its cast end does not spend the charge
    {
        SpellEntry const& slam = SpellRow(eventRow, 1464);
        CheckProcContext ctx(owner, NULL, SpellRow(auraRow, 65156), AuraHandle(holder), &slam,
                             PROC_FLAG_SUCCESSFUL_MELEE_SPELL_HIT, PROC_EX_CAST_END, 0);
        SpellHandlerOutcome<bool> const outcome = registry.Dispatch<CheckProcHook>(65156, ctx);
        CHECK(outcome.IsReturn());
        CHECK(!outcome.GetValue());
    }

    // Slam's hit, Mortal Strike and a swing with no spell: Continue, the engine's own mask test decides
    for (uint32 spellId : { 50782u, 12294u, 0u })
    {
        SpellEntry const& event = SpellRow(eventRow, spellId);
        CheckProcContext ctx(owner, NULL, SpellRow(auraRow, 65156), AuraHandle(holder), spellId ? &event : NULL,
                             PROC_FLAG_SUCCESSFUL_MELEE_SPELL_HIT, PROC_EX_CAST_END, 0);
        SpellHandlerOutcome<bool> const outcome = registry.Dispatch<CheckProcHook>(65156, ctx);
        CHECK(outcome.IsContinue());
        CHECK(!outcome.IsReturn());
    }
}
