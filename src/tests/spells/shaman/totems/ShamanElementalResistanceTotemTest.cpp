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

/// Tests of spells/classes/shaman/totems/ElementalResistanceTotem.cpp: the two rows it registers, in the game's table
/// too, the amount by the caster's level (the client's text of Glyph of Healing Stream Totem), which totems the check
/// refuses, and the rows run on bare creatures (update fields allocated; no world, map, template or AI): the amount of
/// a totem of level 85, and the cast of Healing Stream Totem and Elemental Resistance Totem with no owner. Scenarios 1601
/// and 1602 record the aura on the shaman and on a friend 30 yards away, with and without the glyph.

#include "TestHarness.h"
#include "spells/classes/shaman/totems/ElementalResistanceTotem.h"
#include "spells/SpellScriptHooks.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/shaman/ShamanTestHelpers.h"

#include <cstddef>

using namespace ShamanTests;

TEST(ShamanElementalResistanceTotem_TheFileHoldsItsTwoRowsInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Shaman::RegisterElementalResistanceTotem(registry), uint32(2));
    CHECK_EQ(registry.Count(), std::size_t(2));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(AuraAmountHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(CheckCastHook::Key), std::size_t(1));
    CHECK(registry.Find<AuraAmountHook>(ELEMENTAL_RESISTANCE) != NULL);
    CHECK(registry.Find<CheckCastHook>(ELEMENTAL_RESISTANCE) != NULL);
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(game.Find<AuraAmountHook>(ELEMENTAL_RESISTANCE) == registry.Find<AuraAmountHook>(ELEMENTAL_RESISTANCE));
    CHECK(game.Find<CheckCastHook>(ELEMENTAL_RESISTANCE) == registry.Find<CheckCastHook>(ELEMENTAL_RESISTANCE));
    // Elemental Resistance Totem's summon (8184) and the glyph hold no row of the file.
    for (uint32 spellId : { 8184u, GLYPH_OF_HEALING_STREAM_TOTEM })
    {
        CHECK(registry.Find<AuraAmountHook>(spellId) == NULL);
        CHECK(registry.Find<CheckCastHook>(spellId) == NULL);
    }
}

TEST(ShamanElementalResistanceTotem_TheAmountIsTheClientsLevelFormula)
{
    struct Vector
    {
        uint32 level;
        int32 amount;
    };
    Vector const vectors[] =
    {
        // Up to level 70 the level; from 71 the level and 5 for each level above 70; from 81 7 more for each above 80.
        { 1, 1 }, { 60, 60 }, { 70, 70 }, { 71, 76 }, { 75, 100 }, { 80, 130 }, { 81, 143 }, { 85, 195 },
    };
    for (Vector const& v : vectors)
    {
        CHECK_EQ(Shaman::ElementalResistanceAmount(v.level), v.amount);
    }
}

TEST(ShamanElementalResistanceTotem_OnlyAHealingStreamTotemWithoutTheGlyphIsRefused)
{
    CHECK(Shaman::ElementalResistanceRefused(HEALING_STREAM_TOTEM_ENTRY, false));
    CHECK(!Shaman::ElementalResistanceRefused(HEALING_STREAM_TOTEM_ENTRY, true));
    // Elemental Resistance Totem's own cast, with the glyph or without it, and any other caster.
    CHECK(!Shaman::ElementalResistanceRefused(ELEMENTAL_RESISTANCE_TOTEM_ENTRY, false));
    CHECK(!Shaman::ElementalResistanceRefused(ELEMENTAL_RESISTANCE_TOTEM_ENTRY, true));
    CHECK(!Shaman::ElementalResistanceRefused(0, false));
}

TEST(ShamanElementalResistanceTotem_TheRowsRunOnTheCasterTheContextNames)
{
    SpellRowStorage storage;
    SpellEntry const& resistance = SpellRow(storage, ELEMENTAL_RESISTANCE);
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();

    // The check: a Healing Stream Totem with no owner holds no glyph and is refused without a report; Elemental
    // Resistance Totem passes.
    BareCreature healingStream;
    healingStream.Be(HEALING_STREAM_TOTEM_ENTRY, 3);
    CheckCastContext refused(healingStream, &healingStream, resistance, true);
    SpellHandlerOutcome<SpellCastResult> const outcome = game.Dispatch<CheckCastHook>(ELEMENTAL_RESISTANCE, refused);
    CHECK(outcome.IsReturn());
    CHECK_EQ(int32(outcome.GetValue()), int32(SPELL_FAILED_DONT_REPORT));
    BareCreature elementalResistance;
    elementalResistance.Be(ELEMENTAL_RESISTANCE_TOTEM_ENTRY, 4);
    CheckCastContext passes(elementalResistance, &elementalResistance, resistance, true);
    CHECK(game.Dispatch<CheckCastHook>(ELEMENTAL_RESISTANCE, passes).IsContinue());

    // The amount: the level of the caster for effect 0 (195 for level 85, in place of the effect's 30), nothing for
    // another effect and nothing for an aura with no caster.
    BareCreature totem;
    totem.Be(HEALING_STREAM_TOTEM_ENTRY, 5);
    totem.BeLevel(85);
    BareCreature target;
    target.Be(50249, 6);
    int32 amount = 30;
    AuraAmountContext first(&totem, target, resistance, EFFECT_INDEX_0, amount);
    game.Dispatch<AuraAmountHook>(ELEMENTAL_RESISTANCE, first);
    CHECK_EQ(amount, int32(195));
    amount = 30;
    AuraAmountContext second(&totem, target, resistance, EFFECT_INDEX_1, amount);
    game.Dispatch<AuraAmountHook>(ELEMENTAL_RESISTANCE, second);
    CHECK_EQ(amount, int32(30));
    AuraAmountContext casterless(NULL, target, resistance, EFFECT_INDEX_0, amount);
    game.Dispatch<AuraAmountHook>(ELEMENTAL_RESISTANCE, casterless);
    CHECK_EQ(amount, int32(30));
}
