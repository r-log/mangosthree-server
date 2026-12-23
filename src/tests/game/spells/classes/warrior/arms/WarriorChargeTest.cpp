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

/// Tests of warrior/arms/Charge.cpp: the one row it registers at the dummy-effect hook of Charge (100), in the game's
/// table too; that it runs for the spell's second effect alone, ends the effect with Return and, with neither spell in
/// the test's spell store, casts nothing (the unit's cast returns on the store miss before it touches a map); and the
/// two spells it names. Scenario 1814 records the stun, the rage and the speed of a cast Charge.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "game/spells/classes/warrior/WarriorTestHelpers.h"
#include "spells/classes/warrior/arms/Charge.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "entities/creature/Creature.h"
#include "spells/hooks/DummyEffectHook.h"
#include "entities/unit/UnitAuras.h"

#include <cstddef>
#include <utility>

namespace
{
    uint32 const CHARGE = 100;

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

TEST(WarriorCharge_TheFileHoldsOneDummyEffectRowForChargeInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Warrior::RegisterCharge(registry), uint32(1));
    CHECK_EQ(registry.Count(), std::size_t(1));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(DummyEffectHook::Key), std::size_t(1));
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(registry.Find<DummyEffectHook>(CHARGE) != NULL);
    CHECK(game.Find<DummyEffectHook>(CHARGE) == registry.Find<DummyEffectHook>(CHARGE));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(DummyEffectHook::Key), CHARGE)));

    // Intercept and its stun, Intervene and the two spells the row casts hold no row of this file.
    for (uint32 spellId : { 20252u, 20253u, 3411u, Warrior::CHARGE_STUN, Warrior::CHARGE_RAGE_BONUS })
    {
        CHECK(registry.Find<DummyEffectHook>(spellId) == NULL);
    }
}

TEST(WarriorCharge_TheRowEndsTheSecondEffectAndLeavesTheOthersAlone)
{
    SpellHandlerRegistry registry;
    Warrior::RegisterCharge(registry);
    BareCreature caster;
    BareCreature target;
    SpellRowStorage row;
    int32 value = 150;
    int32 word = 3;

    // The first and third effects are not the dummy effect: Continue, nothing changed.
    for (SpellEffectIndex effect : { EFFECT_INDEX_0, EFFECT_INDEX_2 })
    {
        DummyEffectContext other(caster, &caster, NULL, NULL, SpellRow(row, CHARGE), effect, value, ObjectGuid(),
                                 &target, word);
        SpellHandlerOutcome<void> outcome = registry.Dispatch<DummyEffectHook>(CHARGE, other);
        CHECK(outcome.IsContinue());
        CHECK(!outcome.IsReturn());
    }

    // The second effect ends the effect; the test store holds neither spell, so nothing lands on either unit.
    DummyEffectContext second(caster, &caster, NULL, NULL, SpellRow(row, CHARGE), EFFECT_INDEX_1, value, ObjectGuid(),
                              &target, word);
    SpellHandlerOutcome<void> outcome = registry.Dispatch<DummyEffectHook>(CHARGE, second);
    CHECK(outcome.IsReturn());
    CHECK(!outcome.IsContinue());
    CHECK_EQ(value, int32(150));
    CHECK_EQ(word, int32(3));
    CHECK(caster.Auras().GetSpellAuraHolderMap().empty());
    CHECK(target.Auras().GetSpellAuraHolderMap().empty());

    // With no unit target it still ends the effect.
    DummyEffectContext untargeted(caster, &caster, NULL, NULL, SpellRow(row, CHARGE), EFFECT_INDEX_1, value,
                                  ObjectGuid(), NULL, word);
    CHECK(registry.Dispatch<DummyEffectHook>(CHARGE, untargeted).IsReturn());
    CHECK(caster.Auras().GetSpellAuraHolderMap().empty());
}

TEST(WarriorCharge_TheTwoSpellsItCastsAreTheClientsStunAndRageBonus)
{
    CHECK_EQ(Warrior::CHARGE_STUN, uint32(7922));
    CHECK_EQ(Warrior::CHARGE_RAGE_BONUS, uint32(109128));
}
