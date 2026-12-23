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

/// Tests of spells/classes/shaman/totems/StoneclawTotem.cpp: the row it registers, in the game's table too, which totem
/// slots the shield goes to, the glyph's times four, and the row run on a bare creature (update fields allocated; no
/// world, map, template or AI), which has no owner to shield. Scenario 1615 records the shield on the other three totems
/// and on the shaman, with and without the glyph.

#include "support/TestHarness.h"
#include "spells/classes/shaman/totems/StoneclawTotem.h"
#include "spells/hooks/DummyEffectHook.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "game/spells/classes/shaman/ShamanTestHelpers.h"

#include <cstddef>
#include <cstdint>
#include <vector>

using namespace ShamanTests;

TEST(ShamanStoneclawTotem_TheFileHoldsItsOneRowInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Shaman::RegisterStoneclawTotem(registry), uint32(1));
    CHECK_EQ(registry.Count(), std::size_t(1));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(DummyEffectHook::Key), std::size_t(1));
    CHECK(registry.Find<DummyEffectHook>(STONECLAW_TOTEM_SHIELD) != NULL);
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(game.Find<DummyEffectHook>(STONECLAW_TOTEM_SHIELD) == registry.Find<DummyEffectHook>(STONECLAW_TOTEM_SHIELD));
    // The summon (5730), the absorb (55277) and the glyph (63298) hold no row of the file.
    for (uint32 spellId : { 5730u, 55277u, 63298u })
    {
        CHECK(registry.Find<DummyEffectHook>(spellId) == NULL);
    }
}

TEST(ShamanStoneclawTotem_TheShieldGoesToTheOtherThreeSlotsAndNeverToTheTotemItself)
{
    // The totem stands in the earth slot (1): the fire, water and air totems are shielded, in slot order.
    std::vector<uint32> const fromEarth = Shaman::StoneclawShieldedSlots(1);
    CHECK_EQ(fromEarth.size(), std::size_t(3));
    CHECK_EQ(fromEarth[0], uint32(0));
    CHECK_EQ(fromEarth[1], uint32(2));
    CHECK_EQ(fromEarth[2], uint32(3));
    // Whatever slot it stands in, three slots are shielded and its own is not among them.
    for (uint32 own = 0; own < 4; ++own)
    {
        std::vector<uint32> const slots = Shaman::StoneclawShieldedSlots(own);
        CHECK_EQ(slots.size(), std::size_t(3));
        for (uint32 slot : slots)
        {
            CHECK(slot != own);
            CHECK(slot < 4);
        }
    }
    // A totem that stands in no slot shields all four.
    CHECK_EQ(Shaman::StoneclawShieldedSlots(4).size(), std::size_t(4));
    CHECK_EQ(Shaman::StoneclawShieldedSlots(255).size(), std::size_t(4));
}

TEST(ShamanStoneclawTotem_TheGlyphGivesTheShamanFourTimesTheTotemsShield)
{
    // 9.353 x 443 = 4143 at level 85 (the effect's coefficient and the class -1 scaling of level 85 in the client's data):
    // 4 x that is the text's ${$55328m1*4}, 16572.
    CHECK_EQ(Shaman::StoneclawGlyphShield(4143, 4), int32(16572));
    CHECK_EQ(Shaman::StoneclawGlyphShield(1, 4), int32(4));
    // No shield, or a glyph with no amount, gives nothing.
    CHECK_EQ(Shaman::StoneclawGlyphShield(0, 4), int32(0));
    CHECK_EQ(Shaman::StoneclawGlyphShield(-4143, 4), int32(0));
    CHECK_EQ(Shaman::StoneclawGlyphShield(4143, 0), int32(0));
    CHECK_EQ(Shaman::StoneclawGlyphShield(4143, -4), int32(0));
    // No overflow.
    CHECK_EQ(Shaman::StoneclawGlyphShield(INT32_MAX, 4), INT32_MAX);
    CHECK_EQ(Shaman::StoneclawGlyphShield(INT32_MAX / 2 + 1, 2), INT32_MAX);
}

TEST(ShamanStoneclawTotem_TheRowLeavesAnotherEffectAloneAndEndsTheOneItOwns)
{
    SpellRowStorage storage;
    SpellEntry const& shield = SpellRow(storage, STONECLAW_TOTEM_SHIELD);
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    BareCreature totem;
    totem.Be(STONECLAW_TOTEM_ENTRY, 21);
    int32 value = 4143;
    int32 word = 0;

    // Effect 1 is the totem's own dummy aura: the row does not handle it.
    DummyEffectContext other(totem, NULL, NULL, NULL, shield, EFFECT_INDEX_1, value, ObjectGuid(), NULL, word);
    CHECK(game.Dispatch<DummyEffectHook>(STONECLAW_TOTEM_SHIELD, other).IsContinue());

    // Effect 0 of a totem with no owner: there is no one to shield, and the effect is the script's all the same.
    DummyEffectContext ownerless(totem, NULL, NULL, NULL, shield, EFFECT_INDEX_0, value, ObjectGuid(), NULL, word);
    CHECK(game.Dispatch<DummyEffectHook>(STONECLAW_TOTEM_SHIELD, ownerless).IsReturn());
    CHECK_EQ(value, int32(4143));
    CHECK_EQ(word, int32(0));
}
