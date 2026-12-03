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

/// Tests of spells/classes/shaman/elemental/Thunderstorm.cpp: the two rows it registers, in the game's table too; the two
/// leaves that read the glyph; and what the rows do for a shaman without the glyph and for a heal. Scenario 1683 records
/// the knock-back, the slow and the mana of Thunderstorm with and without the glyph in play.

#include "TestHarness.h"
#include "spells/classes/shaman/elemental/Thunderstorm.h"
#include "spells/SpellScriptHooks.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/shaman/ShamanTestHelpers.h"

#include <cstddef>
#include <list>

using namespace ShamanTests;

namespace
{
    uint32 const THUNDERSTORM = 51490;
    uint32 const THUNDERSTORM_SLOW = 100955;
}

TEST(ShamanThunderstorm_TheFileHoldsItsTwoRowsInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Shaman::RegisterThunderstorm(registry), uint32(2));
    CHECK_EQ(registry.Count(), std::size_t(2));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(AfterHitHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(SelectTargetsHook::Key), std::size_t(1));
    CHECK(registry.Find<AfterHitHook>(THUNDERSTORM) != NULL);
    CHECK(registry.Find<SelectTargetsHook>(THUNDERSTORM) != NULL);
    // The slow is a spell the rows cast, not one they are keyed on.
    CHECK(registry.Find<AfterHitHook>(THUNDERSTORM_SLOW) == NULL);
    CHECK(registry.Find<SelectTargetsHook>(THUNDERSTORM_SLOW) == NULL);
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(game.Find<AfterHitHook>(THUNDERSTORM) == registry.Find<AfterHitHook>(THUNDERSTORM));
    CHECK(game.Find<SelectTargetsHook>(THUNDERSTORM) == registry.Find<SelectTargetsHook>(THUNDERSTORM));
}

TEST(ShamanThunderstorm_TheGlyphTakesBothTheSlowAndTheKnockBack)
{
    // Without the glyph the cast slows and knocks back; with it, neither.
    CHECK(Shaman::ThunderstormSlows(false));
    CHECK(Shaman::ThunderstormKnocks(false));
    CHECK(!Shaman::ThunderstormSlows(true));
    CHECK(!Shaman::ThunderstormKnocks(true));
}

TEST(ShamanThunderstorm_TheRowsLeaveEveryEffectAloneForAShamanWithoutTheGlyph)
{
    SpellRowStorage spellStorage;
    SpellEntry const& storm = SpellRow(spellStorage, THUNDERSTORM);
    BareCreature shaman;
    shaman.Be(50249, 1);
    BareCreature a;
    a.Be(50249, 2);
    BareCreature b;
    b.Be(50249, 3);
    uint32 maxTargets = 0;
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();

    // He holds no glyph: the lists of the damage, the energize and the knock-back keep their units.
    for (int eff = EFFECT_INDEX_0; eff <= EFFECT_INDEX_2; ++eff)
    {
        std::list<Unit*> list = { &a, &b };
        SelectTargetsContext ctx(shaman, storm, SpellEffectIndex(eff), 22, list, maxTargets, NULL);
        CHECK(game.Dispatch<SelectTargetsHook>(THUNDERSTORM, ctx).IsContinue());
        CHECK_EQ(list.size(), std::size_t(2));
    }

    // A heal of the spell's id casts no slow: the row answers at once.
    AfterHitContext heal(shaman, a, storm, 100, false, 0, 0, true);
    CHECK(game.Dispatch<AfterHitHook>(THUNDERSTORM, heal).IsContinue());
}
