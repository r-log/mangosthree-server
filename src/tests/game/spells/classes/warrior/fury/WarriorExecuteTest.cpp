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

/// Tests of warrior/fury/Execute.cpp: the two rows it registers for Execute (5308), one at the effect-value hook and
/// one at the after-cast hook, both in the game's table too; $m1 of the client's text at levels 15, 16, 80 and 85
/// (and with no maximum level); the extra rage taken at 0, 100, 150, 300 and 500 rage left after the cost; the value
/// at attack power 0, 1000 and 1234.5 with none, a quarter, half, three quarters and all of the extra; that the
/// effect-value row leaves a spell the test's store does not hold alone, and that the after-cast row leaves such a
/// spell alone after a hit and after an avoided cast (the store holds no effect rows to take rage by; scenario 1982
/// judges the rage it takes). Scenario 1832 records the damage of three casts at 300, 150 and 100 rage and the rage
/// left after each.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "game/spells/classes/warrior/WarriorTestHelpers.h"
#include "spells/classes/warrior/fury/Execute.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "entities/creature/Creature.h"
#include "spells/hooks/AfterCastHook.h"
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

    // The first effect's 57 and 0.672 a level from level 16 to 80, and the second effect's 20 rage, as the client holds them.
    int32 const BASE_POINTS = 57;
    float const PER_LEVEL = 0.672f;
    int32 const EXTRA_RAGE = 20;
}

TEST(WarriorExecute_TheFileHoldsAnEffectValueRowAndAnAfterCastRowForExecuteInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Warrior::RegisterExecute(registry), uint32(2));
    CHECK_EQ(registry.Count(), std::size_t(2));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(EffectValueHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(AfterCastHook::Key), std::size_t(1));
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(registry.Find<AfterCastHook>(Warrior::EXECUTE) != NULL);
    CHECK(game.Find<AfterCastHook>(Warrior::EXECUTE) == registry.Find<AfterCastHook>(Warrior::EXECUTE));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AfterCastHook::Key), Warrior::EXECUTE)));
    CHECK(registry.Find<EffectValueHook>(Warrior::EXECUTE) != NULL);
    CHECK(game.Find<EffectValueHook>(Warrior::EXECUTE) == registry.Find<EffectValueHook>(Warrior::EXECUTE));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(EffectValueHook::Key), Warrior::EXECUTE)));
    CHECK_EQ(Warrior::EXECUTE, uint32(5308));

    // Heroic Strike and Cleave hold no row of this file.
    for (uint32 spellId : { 78u, 845u })
    {
        CHECK(registry.Find<EffectValueHook>(spellId) == NULL);
    }
}

TEST(WarriorExecute_TheFirstEffectsScaleIsTheClientsAtEachLevel)
{
    // 57 + 0.672 a level over 16, held at level 80: 100 from level 80 on, as the client's text reads it
    CHECK_EQ(Warrior::ExecuteScale(BASE_POINTS, PER_LEVEL, 16, 80, 16), int32(57));
    CHECK_EQ(Warrior::ExecuteScale(BASE_POINTS, PER_LEVEL, 16, 80, 15), int32(57));
    CHECK_EQ(Warrior::ExecuteScale(BASE_POINTS, PER_LEVEL, 16, 80, 1), int32(57));
    CHECK_EQ(Warrior::ExecuteScale(BASE_POINTS, PER_LEVEL, 16, 80, 20), int32(59));
    CHECK_EQ(Warrior::ExecuteScale(BASE_POINTS, PER_LEVEL, 16, 80, 80), int32(100));
    CHECK_EQ(Warrior::ExecuteScale(BASE_POINTS, PER_LEVEL, 16, 80, 85), int32(100));
    // with no maximum level the scale keeps rising
    CHECK_EQ(Warrior::ExecuteScale(BASE_POINTS, PER_LEVEL, 16, 0, 85), int32(103));
}

TEST(WarriorExecute_TheExtraRageIsWhatIsLeftUpToTheSecondEffect)
{
    // tenths of a point: up to 20 rage, which is 200
    CHECK_EQ(Warrior::ExecuteExtraRage(0, EXTRA_RAGE), int32(0));
    CHECK_EQ(Warrior::ExecuteExtraRage(100, EXTRA_RAGE), int32(100));
    CHECK_EQ(Warrior::ExecuteExtraRage(150, EXTRA_RAGE), int32(150));
    CHECK_EQ(Warrior::ExecuteExtraRage(200, EXTRA_RAGE), int32(200));
    CHECK_EQ(Warrior::ExecuteExtraRage(300, EXTRA_RAGE), int32(200));
    CHECK_EQ(Warrior::ExecuteExtraRage(500, EXTRA_RAGE), int32(200));
    CHECK_EQ(Warrior::ExecuteExtraRage(1000, EXTRA_RAGE), int32(200));
    // a spell with no extra rage takes none
    CHECK_EQ(Warrior::ExecuteExtraRage(500, 0), int32(0));
}

TEST(WarriorExecute_SuddenDeathRaisesTheRageLeftToTheKeptRageAndNeverLowersIt)
{
    // rank 2 keeps 10 rage (100 tenths), rank 1 5 (50): 0 left becomes the kept rage, 150 left stays, 100 left stays
    CHECK_EQ(Warrior::ExecuteKeptRage(0, 100), uint32(100));
    CHECK_EQ(Warrior::ExecuteKeptRage(150, 100), uint32(150));
    CHECK_EQ(Warrior::ExecuteKeptRage(100, 100), uint32(100));
    CHECK_EQ(Warrior::ExecuteKeptRage(99, 100), uint32(100));
    CHECK_EQ(Warrior::ExecuteKeptRage(0, 50), uint32(50));
    CHECK_EQ(Warrior::ExecuteKeptRage(70, 50), uint32(70));
    // no talent keeps nothing
    CHECK_EQ(Warrior::ExecuteKeptRage(0, 0), uint32(0));
    CHECK_EQ(Warrior::ExecuteKeptRage(30, 0), uint32(30));
}

TEST(WarriorExecute_TheValueIsTheBaseAndTheShareOfTheExtraTaken)
{
    // attack power 1000 at $m1 100: 10 + 437, and 873 more for all 20 rage
    CHECK_EQ(Warrior::ExecuteValue(1000.0f, 100, 0, 200), int32(447));
    CHECK_EQ(Warrior::ExecuteValue(1000.0f, 100, 50, 200), int32(665));
    CHECK_EQ(Warrior::ExecuteValue(1000.0f, 100, 100, 200), int32(883));
    CHECK_EQ(Warrior::ExecuteValue(1000.0f, 100, 150, 200), int32(1101));
    CHECK_EQ(Warrior::ExecuteValue(1000.0f, 100, 200, 200), int32(1320));
    // at level 16's $m1 of 57
    CHECK_EQ(Warrior::ExecuteValue(1000.0f, 57, 0, 200), int32(259));
    CHECK_EQ(Warrior::ExecuteValue(1000.0f, 57, 200, 200), int32(756));
    // no attack power: the flat 10, and 9 with all the extra (its minus 1)
    CHECK_EQ(Warrior::ExecuteValue(0.0f, 100, 0, 200), int32(10));
    CHECK_EQ(Warrior::ExecuteValue(0.0f, 100, 200, 200), int32(9));
    CHECK_EQ(Warrior::ExecuteValue(1234.5f, 100, 200, 200), int32(1627));
    // an extra with nothing to take it from changes nothing
    CHECK_EQ(Warrior::ExecuteValue(1000.0f, 100, 200, 0), int32(447));
}

TEST(WarriorExecute_TheRowLeavesASpellTheStoreDoesNotHoldAlone)
{
    SpellHandlerRegistry registry;
    Warrior::RegisterExecute(registry);
    BareCreature caster;
    BareCreature target;
    caster.SetInt32Value(UNIT_FIELD_ATTACK_POWER, 1000);
    SpellRowStorage row;

    // With no effect rows to read the row changes nothing and takes no rage.
    for (SpellEffectIndex effect : { EFFECT_INDEX_0, EFFECT_INDEX_1, EFFECT_INDEX_2 })
    {
        int32 value = 101;
        EffectValueContext context(caster, &target, SpellRow(row, Warrior::EXECUTE), effect, value);
        SpellHandlerOutcome<void> outcome = registry.Dispatch<EffectValueHook>(Warrior::EXECUTE, context);
        CHECK(outcome.IsContinue());
        CHECK_EQ(value, int32(101));
    }

    // With no unit target the effect does nothing either.
    int32 value = 101;
    EffectValueContext untargeted(caster, NULL, SpellRow(row, Warrior::EXECUTE), EFFECT_INDEX_0, value);
    registry.Dispatch<EffectValueHook>(Warrior::EXECUTE, untargeted);
    CHECK_EQ(value, int32(101));
}

TEST(WarriorExecute_TheAfterCastRowLeavesARowWithNoEffectsAloneAfterAHitAndAfterAnAvoidedCast)
{
    SpellHandlerRegistry registry;
    Warrior::RegisterExecute(registry);
    BareCreature caster;
    SpellRowStorage row;

    // With no effect rows there is no extra to take, on an avoided cast (0 enemies hit) as after a hit (1).
    for (uint32 enemiesHit : { 0u, 1u })
    {
        AfterCastContext context(caster, SpellRow(row, Warrior::EXECUTE), enemiesHit, NULL, false, 0.0f, 0.0f, 0.0f, 0);
        SpellHandlerOutcome<void> outcome = registry.Dispatch<AfterCastHook>(Warrior::EXECUTE, context);
        CHECK(outcome.IsContinue());
    }
}
