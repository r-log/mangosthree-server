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

/// Tests of warrior/fury/RallyingCry.cpp: the one row it registers at the dummy-effect hook of Rallying Cry (97462), in the
/// game's table too; that it runs for the first effect alone, ends it with Return for a unit with health and casts nothing
/// (the test's spell store lacks the buff: the unit's cast returns on the store miss before it touches a map); the health
/// each member gains, his own share of his own maximum health, truncated; and the two spells. Scenario 1859 records the
/// buff on three group members of different maximum health and its end.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "game/spells/classes/warrior/WarriorTestHelpers.h"
#include "spells/classes/warrior/fury/RallyingCry.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "entities/creature/Creature.h"
#include "spells/hooks/AuraApplyHook.h"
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

            // His maximum health, as the update field holds it.
            void BeMaxHealth(uint32 maxHealth)
            {
                SetUInt32Value(UNIT_FIELD_MAXHEALTH, maxHealth);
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

TEST(WarriorRallyingCry_TheFileHoldsTheDummyEffectRowAndTheBuffsApplyRowInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Warrior::RegisterRallyingCry(registry), uint32(2));
    CHECK_EQ(registry.Count(), std::size_t(2));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(DummyEffectHook::Key), std::size_t(1));
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(registry.Find<DummyEffectHook>(Warrior::RALLYING_CRY) != NULL);
    CHECK(game.Find<DummyEffectHook>(Warrior::RALLYING_CRY) == registry.Find<DummyEffectHook>(Warrior::RALLYING_CRY));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(DummyEffectHook::Key), Warrior::RALLYING_CRY)));

    // The buff the row casts holds the apply row, and no dummy-effect row.
    CHECK(registry.Find<DummyEffectHook>(Warrior::RALLYING_CRY_BUFF) == NULL);
    CHECK_EQ(registry.CountAt(AuraApplyHook::Key), std::size_t(1));
    CHECK(registry.Find<AuraApplyHook>(Warrior::RALLYING_CRY_BUFF) != NULL);
    CHECK(game.Find<AuraApplyHook>(Warrior::RALLYING_CRY_BUFF) == registry.Find<AuraApplyHook>(Warrior::RALLYING_CRY_BUFF));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AuraApplyHook::Key), Warrior::RALLYING_CRY_BUFF)));
}

TEST(WarriorRallyingCry_TheHealthIsTheMembersOwnShareOfHisOwnMaximumTruncated)
{
    // The data's 20 percent of three members of different maxima: each his own.
    CHECK_EQ(Warrior::RallyingCryHealth(180000, 20), int32(36000));
    CHECK_EQ(Warrior::RallyingCryHealth(100000, 20), int32(20000));
    CHECK_EQ(Warrior::RallyingCryHealth(80000, 20), int32(16000));

    // The engine's integer products: 6.6 is 6, 0.8 is 0.
    CHECK_EQ(Warrior::RallyingCryHealth(33, 20), int32(6));
    CHECK_EQ(Warrior::RallyingCryHealth(4, 20), int32(0));

    // The largest maximum does not overflow the product.
    CHECK_EQ(Warrior::RallyingCryHealth(4294967295u, 20), int32(858993459));

    // A value of 0, or below, or a maximum of 0 gives nothing.
    CHECK_EQ(Warrior::RallyingCryHealth(100000, 0), int32(0));
    CHECK_EQ(Warrior::RallyingCryHealth(100000, -20), int32(0));
    CHECK_EQ(Warrior::RallyingCryHealth(0, 20), int32(0));
}

TEST(WarriorRallyingCry_TheRowEndsTheFirstEffectForAUnitWithHealthAndLeavesTheRestAlone)
{
    SpellHandlerRegistry registry;
    Warrior::RegisterRallyingCry(registry);
    BareCreature caster;
    BareCreature member;
    member.BeMaxHealth(100000);
    BareCreature empty;
    SpellRowStorage row;
    int32 value = 20;
    int32 word = 0;

    // The second and third effects are not the dummy effect: Continue, nothing changed.
    for (SpellEffectIndex effect : { EFFECT_INDEX_1, EFFECT_INDEX_2 })
    {
        DummyEffectContext other(caster, &member, NULL, NULL, SpellRow(row, Warrior::RALLYING_CRY), effect, value,
                                 ObjectGuid(), NULL, word);
        SpellHandlerOutcome<void> outcome = registry.Dispatch<DummyEffectHook>(Warrior::RALLYING_CRY, other);
        CHECK(outcome.IsContinue());
        CHECK(!outcome.IsReturn());
    }

    // With no unit the effect has nothing to do: Continue.
    DummyEffectContext untargeted(caster, NULL, NULL, NULL, SpellRow(row, Warrior::RALLYING_CRY), EFFECT_INDEX_0, value,
                                  ObjectGuid(), NULL, word);
    CHECK(registry.Dispatch<DummyEffectHook>(Warrior::RALLYING_CRY, untargeted).IsContinue());

    // The first effect ends the effect for a unit with health; the test store holds neither spell, so nothing lands.
    DummyEffectContext first(caster, &member, NULL, NULL, SpellRow(row, Warrior::RALLYING_CRY), EFFECT_INDEX_0, value,
                             ObjectGuid(), NULL, word);
    SpellHandlerOutcome<void> outcome = registry.Dispatch<DummyEffectHook>(Warrior::RALLYING_CRY, first);
    CHECK(outcome.IsReturn());
    CHECK(!outcome.IsContinue());
    CHECK_EQ(value, int32(20));
    CHECK(caster.Auras().GetSpellAuraHolderMap().empty());
    CHECK(member.Auras().GetSpellAuraHolderMap().empty());

    // A unit with no maximum health gets nothing and the effect still ends.
    DummyEffectContext none(caster, &empty, NULL, NULL, SpellRow(row, Warrior::RALLYING_CRY), EFFECT_INDEX_0, value,
                            ObjectGuid(), NULL, word);
    CHECK(registry.Dispatch<DummyEffectHook>(Warrior::RALLYING_CRY, none).IsReturn());
    CHECK(empty.Auras().GetSpellAuraHolderMap().empty());
}

TEST(WarriorRallyingCry_TheIdsAreTheClientsSpells)
{
    CHECK_EQ(Warrior::RALLYING_CRY, uint32(97462));
    CHECK_EQ(Warrior::RALLYING_CRY_BUFF, uint32(97463));
}
