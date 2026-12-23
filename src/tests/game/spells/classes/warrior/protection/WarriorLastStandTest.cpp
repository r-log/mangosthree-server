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

/// Tests of warrior/protection/LastStand.cpp: its one dummy-effect row on Last Stand (12975), in the game's table and
/// the golden too, and the legacy row it replaces (the warrior dummy-effect row of 12975, in neither); the health (the
/// effect's percent of the maximum health, the fraction cut off: 45000 of 150000); and the row run on bare units: the
/// first effect ends the effect, any other leaves it. The aura's cast (12976) needs a live world (the test's store
/// holds no such spell): scenario 1960 records the maximum health, the gain, the duration and the cooldown.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "game/spells/classes/warrior/WarriorTestHelpers.h"
#include "spells/classes/warrior/protection/LastStand.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/handlers/SpellEffectDummyHandlers.h"
#include "spells/data/SpellMgr.h"
#include "entities/creature/Creature.h"
#include "spells/hooks/DummyEffectHook.h"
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

TEST(WarriorLastStand_TheFileHoldsOneDummyEffectRowInTheGameAndTheLegacyRowIsGone)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Warrior::RegisterLastStand(registry), uint32(1));
    CHECK_EQ(registry.Count(), std::size_t(1));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(DummyEffectHook::Key), std::size_t(1));
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(registry.Find<DummyEffectHook>(Warrior::LAST_STAND) != NULL);
    CHECK(game.Find<DummyEffectHook>(Warrior::LAST_STAND) == registry.Find<DummyEffectHook>(Warrior::LAST_STAND));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(DummyEffectHook::Key), Warrior::LAST_STAND)));

    // The warrior dummy-effect row of 12975 is gone, in the golden and the game's table; the aura holds no row.
    CHECK(!SpellHandlerGolden::Holds(std::make_pair(uint32(SpellEffectDummyGenericSite::Key), Warrior::LAST_STAND)));
    CHECK(game.Find<SpellEffectDummyGenericSite>(Warrior::LAST_STAND) == NULL);
    CHECK(registry.Find<DummyEffectHook>(Warrior::LAST_STAND_HEALTH) == NULL);

    CHECK_EQ(Warrior::LAST_STAND, uint32(12975));
    CHECK_EQ(Warrior::LAST_STAND_HEALTH, uint32(12976));
}

TEST(WarriorLastStand_TheHealthIsTheEffectsPercentOfTheMaximumHealthWithTheFractionCutOff)
{
    // 30 percent of 150000
    CHECK_EQ(Warrior::LastStandHealth(150000, 30), int32(45000));
    // the fraction is cut off: 30 percent of 12345 is 3703.5
    CHECK_EQ(Warrior::LastStandHealth(12345, 30), int32(3703));
    CHECK_EQ(Warrior::LastStandHealth(10, 30), int32(3));
    CHECK_EQ(Warrior::LastStandHealth(3, 30), int32(0));
    // no health or no percent: nothing; a negative percent too
    CHECK_EQ(Warrior::LastStandHealth(0, 30), int32(0));
    CHECK_EQ(Warrior::LastStandHealth(150000, 0), int32(0));
    CHECK_EQ(Warrior::LastStandHealth(150000, -30), int32(0));
    // a maximum health that overflows the product's 32 bits is still reckoned whole
    CHECK_EQ(Warrior::LastStandHealth(4000000000u, 30), int32(1200000000));
}

TEST(WarriorLastStand_TheRowEndsTheFirstEffectAndLeavesTheOthersAlone)
{
    SpellHandlerRegistry registry;
    Warrior::RegisterLastStand(registry);
    BareCreature caster;
    caster.SetInt32Value(UNIT_FIELD_MAXHEALTH, 150000);
    SpellRowStorage row;
    int32 value = 30;
    int32 word = 5;

    // the second and third effects are not the dummy: Continue, nothing changed
    for (SpellEffectIndex effect : { EFFECT_INDEX_1, EFFECT_INDEX_2 })
    {
        DummyEffectContext other(caster, &caster, NULL, NULL, SpellRow(row, Warrior::LAST_STAND), effect, value,
                                 ObjectGuid(), &caster, word);
        SpellHandlerOutcome<void> outcome = registry.Dispatch<DummyEffectHook>(Warrior::LAST_STAND, other);
        CHECK(outcome.IsContinue());
        CHECK(!outcome.IsReturn());
    }

    // the first effect ends the effect; the test store holds no 12976, so nothing lands on the unit
    DummyEffectContext first(caster, &caster, NULL, NULL, SpellRow(row, Warrior::LAST_STAND), EFFECT_INDEX_0, value,
                             ObjectGuid(), &caster, word);
    SpellHandlerOutcome<void> outcome = registry.Dispatch<DummyEffectHook>(Warrior::LAST_STAND, first);
    CHECK(outcome.IsReturn());
    CHECK_EQ(value, int32(30));
    CHECK_EQ(word, int32(5));
    CHECK(caster.Auras().GetSpellAuraHolderMap().empty());
}
