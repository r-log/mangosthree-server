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

/// Tests of warrior/fury/Intercept.cpp: the one after-cast row on Intercept (20252), in the game's table and the golden
/// too; that it goes on (Continue) with or without Juggernaut; that, with the test's spell store holding neither spell,
/// a caster who holds Juggernaut still casts nothing (the unit's cast returns on the store miss before it touches a
/// map); and the two spell ids it names. Scenario 1897 records Charge's cooldown put on by a cast Intercept.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "game/spells/classes/warrior/WarriorTestHelpers.h"
#include "spells/classes/warrior/fury/Intercept.h"
#include "spells/classes/warrior/arms/Juggernaut.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/auras/SpellAuras.h"
#include "entities/creature/Creature.h"
#include "spells/hooks/AfterCastHook.h"
#include "entities/unit/UnitAuras.h"

#include <cstddef>
#include <utility>

namespace
{
    // A creature with its update fields allocated and no world, map, template or AI. The holder HoldAura puts in the
    // holder map is the test's own storage and leaves the map first.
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
}

TEST(WarriorIntercept_TheFileHoldsOneAfterCastRowForInterceptInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Warrior::RegisterIntercept(registry), uint32(1));
    CHECK_EQ(registry.Count(), std::size_t(1));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(AfterCastHook::Key), std::size_t(1));
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(registry.Find<AfterCastHook>(20252) != NULL);
    CHECK(game.Find<AfterCastHook>(20252) == registry.Find<AfterCastHook>(20252));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AfterCastHook::Key), uint32(20252))));
    CHECK_EQ(Warrior::INTERCEPT, uint32(20252));
    CHECK_EQ(Warrior::INTERCEPT_CHARGE_COOLDOWN, uint32(96215));

    // Charge, Intercept's stun and the two shared-cooldown spells hold no row of this file
    for (uint32 spellId : { 100u, 20253u, 96215u, 96216u })
    {
        CHECK(registry.Find<AfterCastHook>(spellId) == NULL);
    }
}

TEST(WarriorIntercept_TheRowGoesOnWithOrWithoutJuggernautAndTheEmptyStoreCastsNothing)
{
    SpellHandlerRegistry registry;
    Warrior::RegisterIntercept(registry);
    BareCreature warrior;
    SpellRowStorage row;
    HolderStorage storage;

    // no Juggernaut: Continue, nothing on the caster
    {
        AfterCastContext ctx(warrior, SpellRow(row, 20252), 1, NULL, false, 0.0f, 0.0f, 0.0f, 0);
        CHECK(registry.Dispatch<AfterCastHook>(20252, ctx).IsContinue());
        CHECK(warrior.Auras().GetSpellAuraHolderMap().empty());
    }

    // Juggernaut held: Continue; the test store holds no 96215, so the cast at himself lands nothing
    warrior.HoldAura(Warrior::JUGGERNAUT, EmptyHolder(storage));
    CHECK(warrior.Auras().HasAura(Warrior::JUGGERNAUT));
    {
        AfterCastContext ctx(warrior, SpellRow(row, 20252), 1, NULL, false, 0.0f, 0.0f, 0.0f, 0);
        CHECK(registry.Dispatch<AfterCastHook>(20252, ctx).IsContinue());
        CHECK_EQ(warrior.Auras().GetSpellAuraHolderMap().size(), std::size_t(1));
        CHECK(!warrior.Auras().HasAura(Warrior::INTERCEPT_CHARGE_COOLDOWN));
    }
}
