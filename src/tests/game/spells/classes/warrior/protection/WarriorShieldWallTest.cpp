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

/// Tests of warrior/protection/ShieldWall.cpp: the one after-cast row it registers on Shield Wall (871), in the game's
/// table too, that the row continues the cast, and the ids it names. Scenario 1853 records Disciplines Excluded (98836)
/// on the warrior and the refusal of the other two disciplines; scenario 1855 records the damage cut.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "game/spells/classes/warrior/WarriorTestHelpers.h"
#include "spells/classes/warrior/protection/ShieldWall.h"
#include "spells/hooks/AfterCastHook.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "entities/creature/Creature.h"
#include "entities/unit/UnitAuras.h"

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
                Auras().GetSpellAuraHolderMap().clear();
                delete[] m_uint32Values;
                m_uint32Values = NULL;
            }

            // His guid, as a unit of the entry and counter carries it.
            void Be(uint32 entry, uint32 counter)
            {
                SetGuidValue(OBJECT_FIELD_GUID, ObjectGuid(HIGHGUID_UNIT, entry, counter));
                SetUInt32Value(OBJECT_FIELD_ENTRY, entry);
            }
    };

    struct SpellRowStorage
    {
        alignas(SpellEntry) unsigned char bytes[sizeof(SpellEntry)];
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
}

TEST(WarriorShieldWall_TheFileHoldsOneAfterCastRowForShieldWallInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Warrior::RegisterShieldWall(registry), uint32(1));
    CHECK_EQ(registry.Count(), std::size_t(1));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(AfterCastHook::Key), std::size_t(1));
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(registry.Find<AfterCastHook>(Warrior::SHIELD_WALL) != NULL);
    CHECK(game.Find<AfterCastHook>(Warrior::SHIELD_WALL) == registry.Find<AfterCastHook>(Warrior::SHIELD_WALL));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AfterCastHook::Key), Warrior::SHIELD_WALL)));

    // Disciplines Excluded itself holds no row.
    CHECK(registry.Find<AfterCastHook>(Warrior::DISCIPLINES_EXCLUDED) == NULL);
}

TEST(WarriorShieldWall_TheRowContinuesAndCastsNothingWhenTheStoreLacksTheAura)
{
    SpellHandlerRegistry registry;
    Warrior::RegisterShieldWall(registry);
    BareCreature warrior;
    warrior.Be(50249, 42);
    SpellRowStorage row;
    AfterCastContext ctx(warrior, SpellRow(row, Warrior::SHIELD_WALL), 0, NULL, false, 0.0f, 0.0f, 0.0f, 0);
    SpellHandlerOutcome<void> outcome = registry.Dispatch<AfterCastHook>(Warrior::SHIELD_WALL, ctx);
    CHECK(outcome.IsContinue());
    CHECK(!outcome.IsReturn());
    CHECK(warrior.Auras().GetSpellAuraHolderMap().empty());
}

TEST(WarriorShieldWall_TheIdsAreTheClientsSpells)
{
    CHECK_EQ(Warrior::SHIELD_WALL, uint32(871));
    CHECK_EQ(Warrior::DISCIPLINES_EXCLUDED, uint32(98836));
}
