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

/// Tests of warrior/fury/Slam.cpp: the one row it registers at the dummy-effect hook of Slam (1464), in the game's table
/// too; that it runs for the first effect alone, ends the effect with Return, with a target and without one, and, with
/// neither spell in the test's spell store, casts nothing (the unit's cast returns on the store miss before it touches a
/// map); and the two spells it names. Scenario 1833 records the hit a cast Slam lands.

#include "TestHarness.h"
#include "SpellHandlerGolden.h"
#include "spells/warrior/WarriorTestHelpers.h"
#include "spells/classes/warrior/fury/Slam.h"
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

TEST(WarriorSlam_TheFileHoldsOneDummyEffectRowForSlamInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Warrior::RegisterSlam(registry), uint32(1));
    CHECK_EQ(registry.Count(), std::size_t(1));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(DummyEffectHook::Key), std::size_t(1));
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(registry.Find<DummyEffectHook>(Warrior::SLAM) != NULL);
    CHECK(game.Find<DummyEffectHook>(Warrior::SLAM) == registry.Find<DummyEffectHook>(Warrior::SLAM));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(DummyEffectHook::Key), Warrior::SLAM)));

    // The hit it casts holds no row of this file.
    CHECK(registry.Find<DummyEffectHook>(Warrior::SLAM_HIT) == NULL);
}

TEST(WarriorSlam_TheRowEndsTheFirstEffectAndLeavesTheOthersAlone)
{
    SpellHandlerRegistry registry;
    Warrior::RegisterSlam(registry);
    BareCreature caster;
    BareCreature target;
    SpellRowStorage row;
    int32 value = 250;
    int32 word = 3;

    // The second and third effects are not the dummy effect: Continue, nothing changed.
    for (SpellEffectIndex effect : { EFFECT_INDEX_1, EFFECT_INDEX_2 })
    {
        DummyEffectContext other(caster, &target, NULL, NULL, SpellRow(row, Warrior::SLAM), effect, value, ObjectGuid(),
                                 &target, word);
        SpellHandlerOutcome<void> outcome = registry.Dispatch<DummyEffectHook>(Warrior::SLAM, other);
        CHECK(outcome.IsContinue());
        CHECK(!outcome.IsReturn());
    }

    // The first effect ends the effect; the test store holds neither spell, so nothing lands on either unit.
    DummyEffectContext first(caster, &target, NULL, NULL, SpellRow(row, Warrior::SLAM), EFFECT_INDEX_0, value,
                             ObjectGuid(), &target, word);
    SpellHandlerOutcome<void> outcome = registry.Dispatch<DummyEffectHook>(Warrior::SLAM, first);
    CHECK(outcome.IsReturn());
    CHECK_EQ(value, int32(250));
    CHECK_EQ(word, int32(3));
    CHECK(caster.GetSpellAuraHolderMap().empty());
    CHECK(target.GetSpellAuraHolderMap().empty());

    // With no unit target it still ends the effect.
    DummyEffectContext untargeted(caster, NULL, NULL, NULL, SpellRow(row, Warrior::SLAM), EFFECT_INDEX_0, value,
                                  ObjectGuid(), NULL, word);
    CHECK(registry.Dispatch<DummyEffectHook>(Warrior::SLAM, untargeted).IsReturn());
}

TEST(WarriorSlam_TheTwoSpellsItNamesAreTheClientsDummyAndHit)
{
    CHECK_EQ(Warrior::SLAM, uint32(1464));
    CHECK_EQ(Warrior::SLAM_HIT, uint32(50782));
}
