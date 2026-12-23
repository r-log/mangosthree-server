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

/// Tests of spells/classes/shaman/totems/EarthbindTotem.cpp: the row it registers, in the game's table too, the number of
/// snares Earthen Power's dispel takes, and the row run on a bare creature (update fields allocated; no world, map,
/// template or AI). Scenario 1618 records a friend under two snares losing both to Earthen Power (59566).

#include "support/TestHarness.h"
#include "spells/classes/shaman/totems/EarthbindTotem.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/CheckCastHook.h"
#include "spells/hooks/EffectValueHook.h"
#include "spells/hooks/PeriodicTickHook.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "game/spells/classes/shaman/ShamanTestHelpers.h"

#include <cstddef>
#include <cstdint>

using namespace ShamanTests;

TEST(ShamanEarthbindTotem_TheFileHoldsItsThreeRowsInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Shaman::RegisterEarthbindTotem(registry), uint32(3));
    CHECK_EQ(registry.Count(), std::size_t(3));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(EffectValueHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(CheckCastHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(PeriodicTickHook::Key), std::size_t(1));
    CHECK(registry.Find<EffectValueHook>(EARTHEN_POWER) != NULL);
    CHECK(registry.Find<PeriodicTickHook>(6474) != NULL);
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(game.Find<EffectValueHook>(EARTHEN_POWER) == registry.Find<EffectValueHook>(EARTHEN_POWER));
    CHECK(game.Find<PeriodicTickHook>(6474) == registry.Find<PeriodicTickHook>(6474));
    // Earthbind Totem's summon (2484), the pulse (3600) and the talent's ranks (51523, 51524) hold no row of the file.
    for (uint32 spellId : { 2484u, 3600u, 51523u, 51524u })
    {
        CHECK(registry.Find<EffectValueHook>(spellId) == NULL);
        CHECK(registry.Find<PeriodicTickHook>(spellId) == NULL);
    }
}

TEST(ShamanEarthbindTotem_APulseFreesTheAlliesOnRankTwoAlwaysAndOnRankOnesChanceOtherwise)
{
    // Rank 2 (effect 0 of 51524 is 100): every pulse, whatever the roll.
    CHECK(Shaman::EarthenPowerPulses(false, true, 0, 50));
    CHECK(Shaman::EarthenPowerPulses(false, true, 99, 50));
    CHECK(Shaman::EarthenPowerPulses(true, true, 99, 50));
    // Rank 1 (50): a roll below the chance wins, a roll at or above it loses.
    CHECK(Shaman::EarthenPowerPulses(true, false, 0, 50));
    CHECK(Shaman::EarthenPowerPulses(true, false, 49, 50));
    CHECK(!Shaman::EarthenPowerPulses(true, false, 50, 50));
    CHECK(!Shaman::EarthenPowerPulses(true, false, 99, 50));
    // No talent: never.
    CHECK(!Shaman::EarthenPowerPulses(false, false, 0, 50));
    CHECK(!Shaman::EarthenPowerPulses(false, false, 0, 100));
}

TEST(ShamanEarthbindTotem_ThePulseRowLeavesATotemWithNoOwnerAlone)
{
    SpellRowStorage storage;
    SpellEntry const& passive = SpellRow(storage, 6474);
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    BareCreature totem;
    totem.Be(EARTHBIND_TOTEM_ENTRY, 52);
    HolderStorage holderStorage;
    uint32 amount = 0;
    // No owner holds the talent: the row goes on to the engine's pulse and casts nothing (the context has no aura).
    PeriodicTickContext tick(totem, NULL, passive, EFFECT_INDEX_0, AuraHandle(EmptyHolder(holderStorage)), amount, true);
    CHECK(game.Dispatch<PeriodicTickHook>(6474, tick).IsContinue());
    PeriodicTickContext other(totem, NULL, passive, EFFECT_INDEX_1, AuraHandle(EmptyHolder(holderStorage)), amount, true);
    CHECK(game.Dispatch<PeriodicTickHook>(6474, other).IsContinue());
}

TEST(ShamanEarthbindTotem_EarthenPowerTakesEverySnare)
{
    // Its one effect has the value 1 in the client's data, which the dispel reads as one holder.
    CHECK_EQ(Shaman::EarthenPowerDispelCount(EFFECT_INDEX_0, 1), INT32_MAX);
    CHECK_EQ(Shaman::EarthenPowerDispelCount(EFFECT_INDEX_0, 0), INT32_MAX);
    // An effect the spell does not have keeps its value.
    CHECK_EQ(Shaman::EarthenPowerDispelCount(EFFECT_INDEX_1, 1), int32(1));
    CHECK_EQ(Shaman::EarthenPowerDispelCount(EFFECT_INDEX_2, 5), int32(5));
}

TEST(ShamanEarthbindTotem_TheRowSetsTheValueOfEffectZeroOnly)
{
    SpellRowStorage storage;
    SpellEntry const& power = SpellRow(storage, EARTHEN_POWER);
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    BareCreature totem;
    totem.Be(EARTHBIND_TOTEM_ENTRY, 51);
    int32 value = 1;
    EffectValueContext first(totem, NULL, power, EFFECT_INDEX_0, value);
    CHECK(game.Dispatch<EffectValueHook>(EARTHEN_POWER, first).IsContinue());
    CHECK_EQ(value, INT32_MAX);
    value = 1;
    EffectValueContext second(totem, NULL, power, EFFECT_INDEX_1, value);
    CHECK(game.Dispatch<EffectValueHook>(EARTHEN_POWER, second).IsContinue());
    CHECK_EQ(value, int32(1));
}
