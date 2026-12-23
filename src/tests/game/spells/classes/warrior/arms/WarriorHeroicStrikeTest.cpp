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

/// Tests of warrior/arms/HeroicStrike.cpp: the one row it registers at the effect-value hook of Heroic Strike (78), in
/// the game's table too; the value the client's text gives (8 and 60 percent of attack power) at attack power 0, 1000
/// and 1234.5; that the row sets the first effect's value from the caster's attack power and leaves the others alone.
/// Scenario 1830 records the damage of a cast Heroic Strike at two attack powers.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "game/spells/classes/warrior/WarriorTestHelpers.h"
#include "spells/classes/warrior/arms/HeroicStrike.h"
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

TEST(WarriorHeroicStrike_TheFileHoldsOneEffectValueRowForHeroicStrikeInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Warrior::RegisterHeroicStrike(registry), uint32(1));
    CHECK_EQ(registry.Count(), std::size_t(1));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(EffectValueHook::Key), std::size_t(1));
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(registry.Find<EffectValueHook>(Warrior::HEROIC_STRIKE) != NULL);
    CHECK(game.Find<EffectValueHook>(Warrior::HEROIC_STRIKE) == registry.Find<EffectValueHook>(Warrior::HEROIC_STRIKE));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(EffectValueHook::Key), Warrior::HEROIC_STRIKE)));
    CHECK_EQ(Warrior::HEROIC_STRIKE, uint32(78));

    // Cleave and Execute hold no row of this file.
    for (uint32 spellId : { 845u, 5308u })
    {
        CHECK(registry.Find<EffectValueHook>(spellId) == NULL);
    }
}

TEST(WarriorHeroicStrike_TheValueIsEightAndSixtyPercentOfAttackPower)
{
    CHECK_EQ(Warrior::HeroicStrikeValue(0.0f), int32(8));
    CHECK_EQ(Warrior::HeroicStrikeValue(1000.0f), int32(608));
    CHECK_EQ(Warrior::HeroicStrikeValue(100.0f), int32(68));
    // the fraction is cut off: 8 + 740.7
    CHECK_EQ(Warrior::HeroicStrikeValue(1234.5f), int32(748));
}

TEST(WarriorHeroicStrike_TheRowSetsTheFirstEffectFromAttackPowerAndLeavesTheOthers)
{
    SpellHandlerRegistry registry;
    Warrior::RegisterHeroicStrike(registry);
    BareCreature caster;
    BareCreature target;
    caster.SetInt32Value(UNIT_FIELD_ATTACK_POWER, 1000);
    SpellRowStorage row;

    int32 value = 5;
    EffectValueContext first(caster, &target, SpellRow(row, Warrior::HEROIC_STRIKE), EFFECT_INDEX_0, value);
    SpellHandlerOutcome<void> outcome = registry.Dispatch<EffectValueHook>(Warrior::HEROIC_STRIKE, first);
    CHECK(outcome.IsContinue());
    CHECK_EQ(value, int32(608));

    // The second effect (the dummy effect with its 60) and the third are not the damage: unchanged.
    for (SpellEffectIndex effect : { EFFECT_INDEX_1, EFFECT_INDEX_2 })
    {
        int32 other = 60;
        EffectValueContext context(caster, &target, SpellRow(row, Warrior::HEROIC_STRIKE), effect, other);
        registry.Dispatch<EffectValueHook>(Warrior::HEROIC_STRIKE, context);
        CHECK_EQ(other, int32(60));
    }

    // A caster with no attack power takes the flat 8.
    BareCreature weak;
    int32 flat = 5;
    EffectValueContext none(weak, &target, SpellRow(row, Warrior::HEROIC_STRIKE), EFFECT_INDEX_0, flat);
    registry.Dispatch<EffectValueHook>(Warrior::HEROIC_STRIKE, none);
    CHECK_EQ(flat, int32(8));
}
