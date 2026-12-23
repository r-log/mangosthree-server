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

/// Tests of warrior/fury/Cleave.cpp: the one row it registers at the effect-value hook of Cleave (845), in the game's
/// table too; the value the client's text gives (6 and 45 percent of attack power) at attack power 0, 1000 and 1234.5;
/// that the row sets the first effect's value from the caster's attack power and leaves the other effects alone.
/// Scenario 1831 records the damage of a cast Cleave on each of its targets, with and without Glyph of Cleaving.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "game/spells/classes/warrior/WarriorTestHelpers.h"
#include "spells/classes/warrior/fury/Cleave.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "entities/creature/Creature.h"
#include "spells/hooks/EffectValueHook.h"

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

TEST(WarriorCleave_TheFileHoldsOneEffectValueRowForCleaveInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Warrior::RegisterCleave(registry), uint32(1));
    CHECK_EQ(registry.Count(), std::size_t(1));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(EffectValueHook::Key), std::size_t(1));
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(registry.Find<EffectValueHook>(Warrior::CLEAVE) != NULL);
    CHECK(game.Find<EffectValueHook>(Warrior::CLEAVE) == registry.Find<EffectValueHook>(Warrior::CLEAVE));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(EffectValueHook::Key), Warrior::CLEAVE)));
    CHECK_EQ(Warrior::CLEAVE, uint32(845));

    // Heroic Strike, Execute and Glyph of Cleaving (58366) hold no row of this file.
    for (uint32 spellId : { 78u, 5308u, 58366u })
    {
        CHECK(registry.Find<EffectValueHook>(spellId) == NULL);
    }
}

TEST(WarriorCleave_TheValueIsSixAndFortyFivePercentOfAttackPower)
{
    CHECK_EQ(Warrior::CleaveValue(0.0f), int32(6));
    CHECK_EQ(Warrior::CleaveValue(1000.0f), int32(456));
    CHECK_EQ(Warrior::CleaveValue(100.0f), int32(51));
    // the fraction is cut off: 6 + 555.525
    CHECK_EQ(Warrior::CleaveValue(1234.5f), int32(561));
}

TEST(WarriorCleave_TheRowSetsTheFirstEffectFromAttackPowerAndLeavesTheOthers)
{
    SpellHandlerRegistry registry;
    Warrior::RegisterCleave(registry);
    BareCreature caster;
    BareCreature target;
    caster.SetInt32Value(UNIT_FIELD_ATTACK_POWER, 1000);
    SpellRowStorage row;

    int32 value = 2;
    EffectValueContext first(caster, &target, SpellRow(row, Warrior::CLEAVE), EFFECT_INDEX_0, value);
    SpellHandlerOutcome<void> outcome = registry.Dispatch<EffectValueHook>(Warrior::CLEAVE, first);
    CHECK(outcome.IsContinue());
    CHECK_EQ(value, int32(456));

    for (SpellEffectIndex effect : { EFFECT_INDEX_1, EFFECT_INDEX_2 })
    {
        int32 other = 20;
        EffectValueContext context(caster, &target, SpellRow(row, Warrior::CLEAVE), effect, other);
        registry.Dispatch<EffectValueHook>(Warrior::CLEAVE, context);
        CHECK_EQ(other, int32(20));
    }

    // Each target of the chain runs the effect again and takes the same value.
    BareCreature second;
    int32 again = 2;
    EffectValueContext chained(caster, &second, SpellRow(row, Warrior::CLEAVE), EFFECT_INDEX_0, again);
    registry.Dispatch<EffectValueHook>(Warrior::CLEAVE, chained);
    CHECK_EQ(again, int32(456));
}
