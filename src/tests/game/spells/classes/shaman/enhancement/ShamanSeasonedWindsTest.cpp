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

/// Tests of spells/classes/shaman/enhancement/SeasonedWinds.cpp: the six rows it registers (Wind Shear's pre-hit row and
/// the aura-amount rows of the five resistance spells), in the game's table too, the talent's formula by level and rank,
/// the school map of a store with no spell data, and what the rows leave alone. Scenario 1714 records the resistance of
/// each school in play, with the school map read from the client's data.

#include "support/TestHarness.h"
#include "spells/classes/shaman/enhancement/SeasonedWinds.h"
#include "spells/hooks/AuraAmountHook.h"
#include "spells/hooks/PreHitHook.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "game/spells/classes/shaman/ShamanTestHelpers.h"

#include <cstddef>

using namespace ShamanTests;

namespace
{
    uint32 const WIND_SHEAR = 57994;
    uint32 const RESISTANCE_SPELLS[] = { 97618, 97619, 97620, 97621, 97622 };
}

TEST(ShamanSeasonedWinds_TheFileHoldsItsSixRowsInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Shaman::RegisterSeasonedWinds(registry), uint32(6));
    CHECK_EQ(registry.Count(), std::size_t(6));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(PreHitHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(AuraAmountHook::Key), std::size_t(5));
    CHECK(registry.Find<PreHitHook>(WIND_SHEAR) != NULL);
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(game.Find<PreHitHook>(WIND_SHEAR) == registry.Find<PreHitHook>(WIND_SHEAR));
    for (uint32 spellId : RESISTANCE_SPELLS)
    {
        CHECK(registry.Find<AuraAmountHook>(spellId) != NULL);
        CHECK(game.Find<AuraAmountHook>(spellId) == registry.Find<AuraAmountHook>(spellId));
        CHECK(registry.Find<PreHitHook>(spellId) == NULL);
    }
    // The talent's ranks (16086, 16544) hold no row of the file.
    CHECK(registry.Find<AuraAmountHook>(16086) == NULL);
    CHECK(registry.Find<AuraAmountHook>(16544) == NULL);
}

TEST(ShamanSeasonedWinds_TheAmountFollowsTheTooltipsFormula)
{
    struct Vector
    {
        uint32 level;
        int32 rankTwo;
        int32 rankOne;
    };
    // L at or below 70; L + 5 (L - 70) up to 80; L + 5 (L - 70) + 7 (L - 80) above. Rank 1 is the floor of the half.
    Vector const vectors[] =
    {
        { 60, 60, 30 },
        { 70, 70, 35 },
        { 71, 76, 38 },
        { 75, 100, 50 },
        { 80, 130, 65 },
        { 81, 143, 71 },
        { 85, 195, 97 },
    };
    for (Vector const& vector : vectors)
    {
        CHECK_EQ(Shaman::SeasonedWindsAmount(vector.level, true), vector.rankTwo);
        CHECK_EQ(Shaman::SeasonedWindsAmount(vector.level, false), vector.rankOne);
    }
}

TEST(ShamanSeasonedWinds_NoSchoolIsNamedWithoutTheDataAndHolyPhysicalAndMasksNameNone)
{
    // The unit-test binary loads no spell data, so no entry names any school here; scenario 1714 records the map the
    // client's data gives (4 Fire 97618, 16 Frost 97619, 8 Nature 97620, 64 Arcane 97621, 32 Shadow 97622). Holy (2),
    // Physical (1), no school and a mask of several bits are named by none in any case.
    for (uint32 school : { 0u, 1u, 2u, 3u, 12u, 126u })
    {
        CHECK_EQ(Shaman::SeasonedWindsSpell(school), uint32(0));
    }
}

TEST(ShamanSeasonedWinds_TheRowsLeaveACasterWithNoTalentAndAHitWithNoCastAlone)
{
    SpellHandlerRegistry registry;
    Shaman::RegisterSeasonedWinds(registry);
    BareCreature caster;
    caster.Be(50249, 4);
    BareCreature target;
    target.Be(50249, 5);
    SpellRowStorage storage;
    SpellEntry const& windShear = SpellRow(storage, WIND_SHEAR);
    // A shaman with no rank (and a target casting nothing) casts nothing and the hit goes on.
    PreHitContext hit(caster, target, windShear, NULL);
    CHECK(registry.Dispatch<PreHitHook>(WIND_SHEAR, hit).IsContinue());

    // No rank held: the amount is 0, on effect 0; another effect's amount stays.
    SpellRowStorage resistanceStorage;
    SpellEntry const& fire = SpellRow(resistanceStorage, 97618);
    int32 amount = 7;
    AuraAmountContext first(&caster, caster, fire, EFFECT_INDEX_0, amount);
    CHECK(registry.Dispatch<AuraAmountHook>(97618, first).IsContinue());
    CHECK_EQ(amount, int32(0));
    amount = 7;
    AuraAmountContext second(&caster, caster, fire, EFFECT_INDEX_1, amount);
    CHECK(registry.Dispatch<AuraAmountHook>(97618, second).IsContinue());
    CHECK_EQ(amount, int32(7));
    // An aura with no caster found holds 0 as well.
    amount = 7;
    AuraAmountContext orphan(NULL, caster, fire, EFFECT_INDEX_0, amount);
    CHECK(registry.Dispatch<AuraAmountHook>(97618, orphan).IsContinue());
    CHECK_EQ(amount, int32(0));
}
