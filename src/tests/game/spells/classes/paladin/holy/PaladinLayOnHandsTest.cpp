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

/// Tests of the after-cast row of spells/classes/paladin/holy/LayOnHands.cpp, Glyph of Divinity's: the two rows the
/// file holds (the pre-hit row of Forbearance, PaladinForbearanceTest's, and this one), in the game's table and the
/// golden too, and what the row does for a paladin who holds no glyph (nothing is cast and the cast goes on). The mana
/// the glyph gives, 10% of the maximum mana through the energize 54986, is scenario 2042's: a cast needs a map, and the
/// glyph's holder is a real one.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "spells/classes/paladin/holy/LayOnHands.h"
#include "game/spells/classes/paladin/PaladinTestHelpers.h"
#include "spells/hooks/AfterCastHook.h"
#include "spells/hooks/PreHitHook.h"

#include <cstddef>
#include <utility>

using namespace PaladinTests;

namespace
{
    uint32 const kLayOnHands = 633;
    uint32 const kGlyphOfDivinity = 54939;
    uint32 const kGlyphOfDivinityMana = 54986;
    uint32 const kGlyphOfLayOnHands = 57955;
}

TEST(PaladinLayOnHands_TheFileHoldsItsPreHitRowAndTheGlyphsAfterCastRowInTheGameAndTheGolden)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Paladin::RegisterLayOnHands(registry), uint32(2));
    CHECK_EQ(registry.Count(), std::size_t(2));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(PreHitHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(AfterCastHook::Key), std::size_t(1));

    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(registry.Find<AfterCastHook>(kLayOnHands) != NULL);
    CHECK(game.Find<AfterCastHook>(kLayOnHands) == registry.Find<AfterCastHook>(kLayOnHands));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AfterCastHook::Key), kLayOnHands)));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(PreHitHook::Key), kLayOnHands)));

    // The row is the spell's, not the glyph's or the energize's: the glyphs are read where Lay on Hands is cast, and
    // the energize is the engine's.
    for (uint32 spellId : { kGlyphOfDivinity, kGlyphOfDivinityMana, kGlyphOfLayOnHands })
    {
        CHECK(registry.Find<AfterCastHook>(spellId) == NULL);
        CHECK(game.Find<AfterCastHook>(spellId) == NULL);
    }
}

TEST(PaladinLayOnHands_ThePaladinWithNoGlyphOfDivinityCastsNothingAndTheCastGoesOn)
{
    SpellHandlerRegistry registry;
    Paladin::RegisterLayOnHands(registry);
    BareCreature paladin;
    paladin.Be(50249, 3);
    BareCreature friendUnit;
    friendUnit.Be(50249, 2);
    SpellRowStorage storage;

    // At a friend and at himself: the row answers Continue and no aura lands on either unit (the test's spell store
    // holds no energize, so even a cast would land none; the cast with the glyph is scenario 2042's)
    AfterCastContext atFriend(paladin, SpellRow(storage, kLayOnHands), 0, &friendUnit, false, 0.0f, 0.0f, 0.0f, 0);
    CHECK(registry.Dispatch<AfterCastHook>(kLayOnHands, atFriend).IsContinue());
    AfterCastContext atSelf(paladin, SpellRow(storage, kLayOnHands), 0, &paladin, false, 0.0f, 0.0f, 0.0f, 0);
    CHECK(registry.Dispatch<AfterCastHook>(kLayOnHands, atSelf).IsContinue());
    CHECK(paladin.Auras().GetSpellAuraHolderMap().empty());
    CHECK(friendUnit.Auras().GetSpellAuraHolderMap().empty());
}
