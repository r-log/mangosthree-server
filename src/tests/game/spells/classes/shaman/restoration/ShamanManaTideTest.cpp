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

/// Tests of spells/classes/shaman/restoration/ManaTide.cpp: the two rows it registers, in the game's table too, the
/// health of the totem it summons, a tenth of the shaman's maximum health (the client's text of Mana Tide Totem, effect
/// 1's 10 percent), and the Spirit its aura gives, the effect's percent of the shaman's Spirit less his timed Spirit
/// buffs. Scenario 1604 records the totem's maximum health against the shaman's; scenario 1730 records the Spirit.

#include "support/TestHarness.h"
#include "spells/classes/shaman/restoration/ManaTide.h"
#include "spells/SpellScriptQueries.h"
#include "spells/hooks/AuraAmountHook.h"
#include "spells/hooks/EffectValueHook.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "game/spells/classes/shaman/ShamanTestHelpers.h"

#include <cstddef>
#include <cstdint>

using namespace ShamanTests;

namespace
{
    /// Mana Tide (16191), the totem's own raid area aura.
    uint32 const MANA_TIDE_AURA = 16191;
}

TEST(ShamanManaTide_TheFileHoldsItsTwoRowsInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Shaman::RegisterManaTide(registry), uint32(2));
    CHECK_EQ(registry.Count(), std::size_t(2));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(EffectValueHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(AuraAmountHook::Key), std::size_t(1));
    CHECK(registry.Find<EffectValueHook>(MANA_TIDE_TOTEM) != NULL);
    CHECK(registry.Find<AuraAmountHook>(MANA_TIDE_AURA) != NULL);
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(game.Find<EffectValueHook>(MANA_TIDE_TOTEM) == registry.Find<EffectValueHook>(MANA_TIDE_TOTEM));
    CHECK(game.Find<AuraAmountHook>(MANA_TIDE_AURA) == registry.Find<AuraAmountHook>(MANA_TIDE_AURA));
    // The summon holds no amount row and the aura no summon row.
    CHECK(registry.Find<EffectValueHook>(MANA_TIDE_AURA) == NULL);
    CHECK(registry.Find<AuraAmountHook>(MANA_TIDE_TOTEM) == NULL);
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

TEST(ShamanManaTide_TheSpiritIsThePercentOfTheLastingSpirit)
{
    struct Vector
    {
        int32 spirit;
        int32 timed;
        int32 percent;
        int32 amount;
    };
    Vector const vectors[] =
    {
        // Twice the Spirit that no timed buff gives.
        { 1000, 0, 200, 2000 }, { 1000, 250, 200, 1500 }, { 1001, 0, 200, 2002 }, { 333, 1, 200, 664 },
        // The percent rounds the product down.
        { 1001, 0, 150, 1501 },
        // Nothing lasting is left, or nothing is asked.
        { 400, 400, 200, 0 }, { 400, 500, 200, 0 }, { 0, 0, 200, 0 }, { 1000, 0, 0, 0 }, { 1000, 0, -200, 0 },
        // No overflow at the largest Spirit.
        { INT32_MAX, 0, 200, INT32_MAX },
    };
    for (Vector const& v : vectors)
    {
        CHECK_EQ(Shaman::ManaTideSpirit(v.spirit, v.timed, v.percent), v.amount);
    }
}

TEST(ShamanManaTide_TheAmountRowKeepsTheAmountOfATotemWithNoPlayerOwnerAndOfAnotherEffect)
{
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    SpellRowStorage storage;
    SpellEntry const& aura = SpellRow(storage, MANA_TIDE_AURA);
    BareCreature totem;
    totem.Be(10467, 5);
    BareCreature friendUnit;
    friendUnit.Be(50249, 6);

    // A totem with no owner has no Spirit to read: the effect's own 200 stays.
    int32 amount = 200;
    AuraAmountContext noOwner(&totem, friendUnit, aura, EFFECT_INDEX_0, amount);
    CHECK(game.Dispatch<AuraAmountHook>(MANA_TIDE_AURA, noOwner).IsContinue());
    CHECK_EQ(amount, int32(200));

    // An aura with no caster keeps it too.
    AuraAmountContext noCaster(NULL, friendUnit, aura, EFFECT_INDEX_0, amount);
    CHECK(game.Dispatch<AuraAmountHook>(MANA_TIDE_AURA, noCaster).IsContinue());
    CHECK_EQ(amount, int32(200));

    // Effect 1 is the periodic trigger of the dummy: its amount is left alone.
    int32 period = 0;
    AuraAmountContext other(&totem, friendUnit, aura, EFFECT_INDEX_1, period);
    CHECK(game.Dispatch<AuraAmountHook>(MANA_TIDE_AURA, other).IsContinue());
    CHECK_EQ(period, int32(0));
}

TEST(ShamanManaTide_ATimedStatBonusIsZeroForAUnitWithNoAuras)
{
    // The sum over the unit's stat auras that run out; a unit with none has none, whatever the stat. Scenario 1730
    // records a timed Spirit buff left out and the lasting ones kept, on a staged shaman.
    BareCreature unit;
    unit.Be(50249, 7);
    for (Stats stat : { STAT_STRENGTH, STAT_AGILITY, STAT_STAMINA, STAT_INTELLECT, STAT_SPIRIT })
    {
        CHECK_EQ(Spells::TimedStatBonus(unit, stat), int32(0));
        CHECK_EQ(Spells::StatAuraAmounts(unit, stat, 16191), int32(0));
    }
}
