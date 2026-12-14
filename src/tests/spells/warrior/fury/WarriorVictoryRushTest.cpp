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

/// Tests of warrior/fury/VictoryRush.cpp: the one row it registers at the effect-value hook of Victory Rush (34428), in
/// the game's table too; the value the spell's 56 percent gives at attack power 0, 1000 and 1234.5; that the row sets the
/// first effect's value from the caster's attack power and leaves the others alone. The aura state the row clears
/// (Victorious's) is a flag of the unit's own field and is judged by scenario 1834, with the heal and the refused second
/// cast.

#include "TestHarness.h"
#include "SpellHandlerGolden.h"
#include "spells/warrior/WarriorTestHelpers.h"
#include "spells/classes/warrior/fury/VictoryRush.h"
#include "spells/handlers/SpellHandlerRegistry.h"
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

TEST(WarriorVictoryRush_TheFileHoldsOneEffectValueRowForVictoryRushInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Warrior::RegisterVictoryRush(registry), uint32(1));
    CHECK_EQ(registry.Count(), std::size_t(1));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(EffectValueHook::Key), std::size_t(1));
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(registry.Find<EffectValueHook>(Warrior::VICTORY_RUSH) != NULL);
    CHECK(game.Find<EffectValueHook>(Warrior::VICTORY_RUSH) == registry.Find<EffectValueHook>(Warrior::VICTORY_RUSH));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(EffectValueHook::Key), Warrior::VICTORY_RUSH)));
    CHECK_EQ(Warrior::VICTORY_RUSH, uint32(34428));

    // Victorious (32216) holds no row of this file.
    CHECK(registry.Find<EffectValueHook>(32216) == NULL);
}

TEST(WarriorVictoryRush_TheValueIsTheSpellsPercentOfAttackPower)
{
    CHECK_EQ(Warrior::VictoryRushValue(56, 0.0f), int32(0));
    CHECK_EQ(Warrior::VictoryRushValue(56, 1000.0f), int32(560));
    CHECK_EQ(Warrior::VictoryRushValue(56, 100.0f), int32(56));
    // the fraction is cut off: 691.32
    CHECK_EQ(Warrior::VictoryRushValue(56, 1234.5f), int32(691));
    CHECK_EQ(Warrior::VictoryRushValue(0, 1000.0f), int32(0));
}

TEST(WarriorVictoryRush_WarAcademyRaisesTheValueByItsRanksPercent)
{
    // 56 percent of 1000 attack power is 560: War Academy's 5, 10 and 15 percent make 588, 616 and 644; none keeps 560
    int32 const base = Warrior::VictoryRushValue(56, 1000.0f);
    CHECK_EQ(Warrior::WarAcademyValue(base, 0), int32(560));
    CHECK_EQ(Warrior::WarAcademyValue(base, 5), int32(588));
    CHECK_EQ(Warrior::WarAcademyValue(base, 10), int32(616));
    CHECK_EQ(Warrior::WarAcademyValue(base, 15), int32(644));
    // the fraction is cut off: 691 * 1.15 = 794.65
    CHECK_EQ(Warrior::WarAcademyValue(691, 15), int32(794));
    CHECK_EQ(Warrior::WarAcademyValue(0, 15), int32(0));
}

TEST(WarriorVictoryRush_TheRowSetsTheFirstEffectFromAttackPowerAndLeavesTheOthers)
{
    SpellHandlerRegistry registry;
    Warrior::RegisterVictoryRush(registry);
    BareCreature caster;
    BareCreature target;
    caster.SetInt32Value(UNIT_FIELD_ATTACK_POWER, 1000);
    SpellRowStorage row;

    int32 value = 56;
    EffectValueContext first(caster, &target, SpellRow(row, Warrior::VICTORY_RUSH), EFFECT_INDEX_0, value);
    SpellHandlerOutcome<void> outcome = registry.Dispatch<EffectValueHook>(Warrior::VICTORY_RUSH, first);
    CHECK(outcome.IsContinue());
    CHECK_EQ(value, int32(560));

    // The third effect (the heal's 20 percent) is not the damage: unchanged.
    for (SpellEffectIndex effect : { EFFECT_INDEX_1, EFFECT_INDEX_2 })
    {
        int32 other = 20;
        EffectValueContext context(caster, &target, SpellRow(row, Warrior::VICTORY_RUSH), effect, other);
        registry.Dispatch<EffectValueHook>(Warrior::VICTORY_RUSH, context);
        CHECK_EQ(other, int32(20));
    }
}
