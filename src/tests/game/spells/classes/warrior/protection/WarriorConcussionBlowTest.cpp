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

/// Tests of warrior/protection/ConcussionBlow.cpp: its one effect-value row on Concussion Blow (12809), in the game's
/// table and the golden too; the damage (the percent of attack power, the fraction cut off: 7500 of 10000 at 75
/// percent); and the row run on a bare unit at the effects that do not reach the percent's own reckoning (the stun and
/// the dummy effect leave the value alone). The school damage effect's own value (the percent the dummy effect holds
/// as a cast reckons it) needs the spell's records: scenario 1961 records the damage at two attack powers, the stun
/// and the cooldown.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "game/spells/classes/warrior/WarriorTestHelpers.h"
#include "spells/classes/warrior/protection/ConcussionBlow.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/data/SpellMgr.h"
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

TEST(WarriorConcussionBlow_TheFileHoldsOneEffectValueRowInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Warrior::RegisterConcussionBlow(registry), uint32(1));
    CHECK_EQ(registry.Count(), std::size_t(1));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(EffectValueHook::Key), std::size_t(1));
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(registry.Find<EffectValueHook>(Warrior::CONCUSSION_BLOW) != NULL);
    CHECK(game.Find<EffectValueHook>(Warrior::CONCUSSION_BLOW) ==
          registry.Find<EffectValueHook>(Warrior::CONCUSSION_BLOW));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(EffectValueHook::Key), Warrior::CONCUSSION_BLOW)));
    CHECK_EQ(Warrior::CONCUSSION_BLOW, uint32(12809));
}

TEST(WarriorConcussionBlow_TheValueIsThePercentOfAttackPowerWithTheFractionCutOff)
{
    // the third effect's 75 over a hundred of attack power
    CHECK_EQ(Warrior::ConcussionBlowValue(75, 10000.0f), int32(7500));
    CHECK_EQ(Warrior::ConcussionBlowValue(75, 100.0f), int32(75));
    // the fraction is cut off: 925.875
    CHECK_EQ(Warrior::ConcussionBlowValue(75, 1234.5f), int32(925));
    // no percent or no attack power: nothing
    CHECK_EQ(Warrior::ConcussionBlowValue(0, 10000.0f), int32(0));
    CHECK_EQ(Warrior::ConcussionBlowValue(-75, 10000.0f), int32(0));
    CHECK_EQ(Warrior::ConcussionBlowValue(75, 0.0f), int32(0));
    CHECK_EQ(Warrior::ConcussionBlowValue(75, -5.0f), int32(0));
}

TEST(WarriorConcussionBlow_TheRowLeavesTheStunAndTheDummyEffectAlone)
{
    SpellHandlerRegistry registry;
    Warrior::RegisterConcussionBlow(registry);
    BareCreature caster;
    BareCreature target;
    caster.SetInt32Value(UNIT_FIELD_ATTACK_POWER, 10000);
    SpellRowStorage row;

    // the stun (effect 0) and the dummy effect (effect 2) carry no damage: Continue, the value as it was
    for (SpellEffectIndex effect : { EFFECT_INDEX_0, EFFECT_INDEX_2 })
    {
        int32 value = 75;
        EffectValueContext context(caster, &target, SpellRow(row, Warrior::CONCUSSION_BLOW), effect, value);
        SpellHandlerOutcome<void> outcome = registry.Dispatch<EffectValueHook>(Warrior::CONCUSSION_BLOW, context);
        CHECK(outcome.IsContinue());
        CHECK(!outcome.IsReturn());
        CHECK_EQ(value, int32(75));
    }
}
