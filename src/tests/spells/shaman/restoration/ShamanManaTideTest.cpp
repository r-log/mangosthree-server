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

/// Tests of spells/classes/shaman/restoration/ManaTide.cpp: the row it registers, in the game's table too, and the
/// health of the totem it summons, a tenth of the shaman's maximum health (the client's text of Mana Tide Totem, effect
/// 1's 10 percent). Scenario 1604 records the totem's maximum health against the shaman's.

#include "TestHarness.h"
#include "spells/classes/shaman/restoration/ManaTide.h"
#include "spells/SpellScriptHooks.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/shaman/ShamanTestHelpers.h"

#include <cstddef>
#include <cstdint>

using namespace ShamanTests;

TEST(ShamanManaTide_TheFileHoldsItsOneRowInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Shaman::RegisterManaTide(registry), uint32(1));
    CHECK_EQ(registry.Count(), std::size_t(1));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(EffectValueHook::Key), std::size_t(1));
    CHECK(registry.Find<EffectValueHook>(MANA_TIDE_TOTEM) != NULL);
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(game.Find<EffectValueHook>(MANA_TIDE_TOTEM) == registry.Find<EffectValueHook>(MANA_TIDE_TOTEM));
    // Mana Tide (16191), the totem's aura, is the Restoration wave's and holds no row of the file.
    CHECK(registry.Find<EffectValueHook>(16191) == NULL);
}

TEST(ShamanManaTide_TheTotemHasThePercentOfTheShamansMaximumHealth)
{
    struct Vector
    {
        uint32 maxHealth;
        int32 percent;
        uint32 health;
    };
    Vector const vectors[] =
    {
        // A tenth of the shaman's maximum health, rounded down.
        { 85000, 10, 8500 }, { 99, 10, 9 }, { 9, 10, 0 }, { 123456, 10, 12345 },
        // No overflow at the largest health.
        { UINT32_MAX, 10, 429496729 },
        // No percent: no health, so the summon keeps the effect's own value.
        { 85000, 0, 0 }, { 85000, -10, 0 },
    };
    for (Vector const& v : vectors)
    {
        CHECK_EQ(Shaman::ManaTideHealth(v.maxHealth, v.percent), v.health);
    }
}

TEST(ShamanManaTide_TheRowLeavesTheEffectsOtherThanTheSummon)
{
    SpellRowStorage storage;
    SpellEntry const& totem = SpellRow(storage, MANA_TIDE_TOTEM);
    BareCreature shaman;
    shaman.Be(50249, 7);
    shaman.BeMaxHealth(85000);
    // Effect 1 holds the percent and is no summon: its value stays.
    int32 value = 10;
    EffectValueContext percent(shaman, NULL, totem, EFFECT_INDEX_1, value);
    CHECK(SpellHandlerRegistry::Game().Dispatch<EffectValueHook>(MANA_TIDE_TOTEM, percent).IsContinue());
    CHECK_EQ(value, int32(10));
}
