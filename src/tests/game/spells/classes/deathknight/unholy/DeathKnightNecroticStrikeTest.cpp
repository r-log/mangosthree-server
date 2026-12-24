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

/// Tests of deathknight/unholy/NecroticStrike.cpp: its aura-amount row on 73975 (in the game's table and the golden
/// too), the absorb it reckons and the casters it leaves alone. A refresh on a unit that holds the absorb needs the
/// spell store: a scenario of the death knight's campaign judges it.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "spells/classes/deathknight/unholy/NecroticStrike.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/data/SpellMgr.h"
#include "spells/hooks/AuraAmountHook.h"
#include "entities/creature/Creature.h"

#include <cstddef>
#include <utility>

namespace
{
    // A creature with its update fields allocated and no world, map, template or AI.
    class BareCreature : public Creature
    {
        public:
            explicit BareCreature(uint8 classId)
            {
                _InitValues();
                SetByteValue(UNIT_FIELD_BYTES_0, 1, classId);
                SetInt32Value(UNIT_FIELD_ATTACK_POWER, 10000);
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

    int32 AmountAfter(SpellHandlerRegistry const& registry, Unit* caster, Unit& target, SpellEffectIndex effect)
    {
        SpellRowStorage storage = {};
        SpellEntry const& spell = *reinterpret_cast<SpellEntry const*>(storage.bytes);
        int32 amount = 1;
        AuraAmountContext ctx(caster, target, spell, effect, amount);
        registry.Dispatch<AuraAmountHook>(73975, ctx);
        return amount;
    }
}

TEST(DeathKnightNecroticStrike_TheFileHoldsOneAuraAmountRowInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(DeathKnight::RegisterNecroticStrike(registry), uint32(1));
    CHECK_EQ(registry.Count(), std::size_t(1));
    CHECK_EQ(registry.CountAt(AuraAmountHook::Key), std::size_t(1));
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(game.Find<AuraAmountHook>(73975) == registry.Find<AuraAmountHook>(73975));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AuraAmountHook::Key), uint32(73975))));
}

TEST(DeathKnightNecroticStrike_TheAbsorbIsSeventyPercentOfAttackPowerAndWhatIsLeft)
{
    CHECK_EQ(DeathKnight::NecroticStrikeShare(10000.0f), int32(7000));
    CHECK_EQ(DeathKnight::NecroticStrikeAbsorb(10000.0f, 0, 0), int32(7000));
    CHECK_EQ(DeathKnight::NecroticStrikeAbsorb(10000.0f, 0, 4000), int32(11000));
    CHECK_EQ(DeathKnight::NecroticStrikeAbsorb(10000.0f, 0, -1), int32(7000));
    CHECK_EQ(DeathKnight::NecroticStrikeAbsorb(-5.0f, 0, 0), int32(0));
}

TEST(DeathKnightNecroticStrike_ResilienceTakesFromTheNewShareAlone)
{
    CHECK_EQ(DeathKnight::NecroticStrikeAbsorb(10000.0f, 1400, 0), int32(5600));
    CHECK_EQ(DeathKnight::NecroticStrikeAbsorb(10000.0f, 1400, 4000), int32(9600));
    CHECK_EQ(DeathKnight::NecroticStrikeAbsorb(10000.0f, 9000, 4000), int32(4000));
    CHECK_EQ(DeathKnight::NecroticStrikeAbsorb(10000.0f, -5, 0), int32(7000));
}

TEST(DeathKnightNecroticStrike_OnlyADeathKnightsAbsorbIsSized)
{
    SpellHandlerRegistry registry;
    DeathKnight::RegisterNecroticStrike(registry);
    BareCreature knight(CLASS_DEATH_KNIGHT);
    BareCreature warrior(CLASS_WARRIOR);
    BareCreature target(CLASS_WARRIOR);

    CHECK_EQ(AmountAfter(registry, &knight, target, EFFECT_INDEX_0), int32(7000));
    CHECK_EQ(AmountAfter(registry, &knight, target, EFFECT_INDEX_2), int32(1));
    CHECK_EQ(AmountAfter(registry, &warrior, target, EFFECT_INDEX_0), int32(1));
    CHECK_EQ(AmountAfter(registry, NULL, target, EFFECT_INDEX_0), int32(1));
}
