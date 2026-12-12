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

/// Tests of warrior/protection/Intervene.cpp: the one row it registers at the aura-apply hook of Intervene's buff
/// (3411), in the game's table too; that it never skips the holder's boosts, before the stacking checks or at them,
/// and, with the cut not in the test's spell store, casts nothing (the unit's cast returns on the store miss before it
/// touches a map); and the ids of the buff and the cut. Scenario 1817 records the friend's threat falling by a tenth.

#include "TestHarness.h"
#include "SpellHandlerGolden.h"
#include "spells/warrior/WarriorTestHelpers.h"
#include "spells/classes/warrior/protection/Intervene.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/auras/SpellAuras.h"
#include "Creature.h"

#include <cstddef>
#include <utility>

namespace
{
    uint32 const INTERVENE = 3411;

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
}

TEST(WarriorIntervene_TheFileHoldsOneAuraApplyRowForTheBuffInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Warrior::RegisterIntervene(registry), uint32(1));
    CHECK_EQ(registry.Count(), std::size_t(1));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(AuraApplyHook::Key), std::size_t(1));
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(registry.Find<AuraApplyHook>(INTERVENE) != NULL);
    CHECK(game.Find<AuraApplyHook>(INTERVENE) == registry.Find<AuraApplyHook>(INTERVENE));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AuraApplyHook::Key), INTERVENE)));

    // The threat cut and Intercept hold no row of this file.
    for (uint32 spellId : { Warrior::INTERVENE_THREAT_CUT, 20252u, 100u })
    {
        CHECK(registry.Find<AuraApplyHook>(spellId) == NULL);
    }
}

TEST(WarriorIntervene_TheRowNeverSkipsTheBoostsAndCastsNothingWhenTheStoreLacksTheCut)
{
    SpellHandlerRegistry registry;
    Warrior::RegisterIntervene(registry);
    BareCreature friendUnit;
    BareCreature warrior;
    SpellRowStorage row;
    HolderStorage storage;
    SpellAuraHolder& holder = EmptyHolder(storage);

    for (bool real : { false, true })
    {
        AuraApplyContext ctx(friendUnit, &warrior, SpellRow(row, INTERVENE), AuraHandle(holder), real);
        SpellHandlerOutcome<void> outcome = registry.Dispatch<AuraApplyHook>(INTERVENE, ctx);
        CHECK(outcome.IsContinue());
        CHECK(!outcome.IsReturn());
        CHECK(friendUnit.GetSpellAuraHolderMap().empty());
        CHECK(warrior.GetSpellAuraHolderMap().empty());
    }
}

TEST(WarriorIntervene_TheBuffAndTheCutAreTheClientsSpells)
{
    CHECK_EQ(Warrior::INTERVENE_BUFF, uint32(3411));
    CHECK_EQ(Warrior::INTERVENE_THREAT_CUT, uint32(59667));
}
