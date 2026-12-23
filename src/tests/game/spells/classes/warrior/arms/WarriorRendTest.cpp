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

/// Tests of warrior/arms/Rend.cpp: the two rows it registers for Rend's bleed (94009), the aura-amount row and the
/// removal row, in the game's table too; the weapon term the client's text gives (a quarter of the main hand's mean
/// damage plus its attack power share) at several weapons and attack powers; that the row adds the term to the first
/// effect's amount and leaves the others, and an aura with no caster, alone. Scenario 1838 records the ticks of a cast
/// Rend at two attack powers.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "game/spells/classes/warrior/WarriorTestHelpers.h"
#include "spells/classes/warrior/arms/Rend.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "entities/creature/Creature.h"
#include "spells/hooks/AuraAmountHook.h"
#include "spells/hooks/AuraRemoveHook.h"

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

TEST(WarriorRend_TheFileHoldsTheAuraAmountRowAndTheRemovalRowForRendsBleedInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Warrior::RegisterRend(registry), uint32(2));
    CHECK_EQ(registry.Count(), std::size_t(2));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(AuraAmountHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(AuraRemoveHook::Key), std::size_t(1));
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(registry.Find<AuraAmountHook>(Warrior::REND_BLEED) != NULL);
    CHECK(game.Find<AuraAmountHook>(Warrior::REND_BLEED) == registry.Find<AuraAmountHook>(Warrior::REND_BLEED));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AuraAmountHook::Key), Warrior::REND_BLEED)));
    CHECK(registry.Find<AuraRemoveHook>(Warrior::REND_BLEED) != NULL);
    CHECK(game.Find<AuraRemoveHook>(Warrior::REND_BLEED) == registry.Find<AuraRemoveHook>(Warrior::REND_BLEED));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AuraRemoveHook::Key), Warrior::REND_BLEED)));
    CHECK_EQ(Warrior::REND_BLEED, uint32(94009));

    // Rend's cast (772) holds no row of this file.
    CHECK(registry.Find<AuraAmountHook>(772) == NULL);
}

TEST(WarriorRend_TheTermIsAQuarterOfTheWeaponsMeanAndItsAttackPowerShare)
{
    // no weapon, no attack power
    CHECK_EQ(Warrior::RendTickBonus(0.0f, 0.0f, 0.0f, 3600), int32(0));
    // a 400 to 600 weapon at no attack power: a quarter of 500
    CHECK_EQ(Warrior::RendTickBonus(400.0f, 600.0f, 0.0f, 3600), int32(125));
    // attack power 1400 over 14 is 100 a second, 3.6 s of it is 360: a quarter of 500 + 360
    CHECK_EQ(Warrior::RendTickBonus(400.0f, 600.0f, 1400.0f, 3600), int32(215));
    // the same weapon at a 2 s speed: 200 of it, a quarter of 700
    CHECK_EQ(Warrior::RendTickBonus(400.0f, 600.0f, 1400.0f, 2000), int32(175));
    // the fraction is cut off: a quarter of 900 + 1234.5 x 2 / 14 (176.36) is 269.09
    CHECK_EQ(Warrior::RendTickBonus(800.0f, 1000.0f, 1234.5f, 2000), int32(269));
    CHECK_EQ(Warrior::RendTickBonus(1.0f, 2.0f, 0.0f, 3600), int32(0));
}

TEST(WarriorRend_TheRowAddsTheTermToTheFirstEffectAndLeavesTheOthers)
{
    SpellHandlerRegistry registry;
    Warrior::RegisterRend(registry);
    BareCreature caster;
    caster.SetBaseWeaponDamage(BASE_ATTACK, MINDAMAGE, 400.0f);
    caster.SetBaseWeaponDamage(BASE_ATTACK, MAXDAMAGE, 600.0f);
    caster.SetInt32Value(UNIT_FIELD_ATTACK_POWER, 1400);
    caster.SetAttackTime(BASE_ATTACK, 3600);
    BareCreature target;
    SpellRowStorage row;

    // a test value for the bleed's base (at level 85 the real one is 105) and the term of 215
    int32 amount = 5;
    AuraAmountContext first(&caster, target, SpellRow(row, Warrior::REND_BLEED), EFFECT_INDEX_0, amount);
    SpellHandlerOutcome<void> outcome = registry.Dispatch<AuraAmountHook>(Warrior::REND_BLEED, first);
    CHECK(outcome.IsContinue());
    CHECK_EQ(amount, int32(220));

    // the other effects keep their amount
    for (SpellEffectIndex effect : { EFFECT_INDEX_1, EFFECT_INDEX_2 })
    {
        int32 other = 7;
        AuraAmountContext context(&caster, target, SpellRow(row, Warrior::REND_BLEED), effect, other);
        registry.Dispatch<AuraAmountHook>(Warrior::REND_BLEED, context);
        CHECK_EQ(other, int32(7));
    }

    // an aura with no caster keeps its amount
    int32 alone = 5;
    AuraAmountContext noCaster(NULL, target, SpellRow(row, Warrior::REND_BLEED), EFFECT_INDEX_0, alone);
    registry.Dispatch<AuraAmountHook>(Warrior::REND_BLEED, noCaster);
    CHECK_EQ(alone, int32(5));
}
