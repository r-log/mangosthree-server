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

/// Tests of spells/classes/shaman/restoration/CleansingWaters.cpp: the one after-cast row it registers on Cleanse Spirit
/// (in the game's table and the golden too), the heal each rank casts, and that a cast which dispelled nothing casts
/// nothing. A cast that dispelled needs a live target, the spell store and a map, which a bare creature has not:
/// scenario 1733 records the heal, its band, the 6 second limit, the Magic removal of Improved Cleanse Spirit and the
/// cast that had nothing to remove.

#include "support/TestHarness.h"
#include "spells/classes/shaman/restoration/CleansingWaters.h"
#include "spells/hooks/AfterCastHook.h"
#include "spells/data/SpellMgr.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "game/spells/classes/shaman/ShamanTestHelpers.h"
#include "support/SpellHandlerGolden.h"

#include <cstddef>
#include <utility>

using namespace ShamanTests;

namespace
{
    uint32 const CLEANSE_SPIRIT = 51886;
}

TEST(ShamanCleansingWaters_TheFileHoldsItsOneRowInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Shaman::RegisterCleansingWaters(registry), uint32(1));
    CHECK_EQ(registry.Count(), std::size_t(1));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(AfterCastHook::Key), std::size_t(1));
    CHECK(registry.Find<AfterCastHook>(CLEANSE_SPIRIT) != NULL);
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(game.Find<AfterCastHook>(CLEANSE_SPIRIT) == registry.Find<AfterCastHook>(CLEANSE_SPIRIT));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AfterCastHook::Key), CLEANSE_SPIRIT)));
    // The talent's ranks and the heals hold no row of the file
    for (uint32 other : { 86959u, 86962u, 86961u, 86958u })
    {
        CHECK(registry.Find<AfterCastHook>(other) == NULL);
    }
}

TEST(ShamanCleansingWaters_EachRankCastsItsOwnHeal)
{
    CHECK_EQ(Shaman::CleansingWatersHeal(86962), uint32(86958));
    CHECK_EQ(Shaman::CleansingWatersHeal(86959), uint32(86961));
    // Any other spell casts no heal
    for (uint32 other : { 86958u, 86961u, 51886u, 77130u, 0u })
    {
        CHECK_EQ(Shaman::CleansingWatersHeal(other), uint32(0));
    }
}

TEST(ShamanCleansingWaters_ACastThatDispelledNothingCastsNothing)
{
    SpellHandlerRegistry registry;
    Shaman::RegisterCleansingWaters(registry);
    BareCreature caster;
    caster.Be(50249, 21);
    BareCreature target;
    target.Be(50249, 22);
    SpellRowStorage storage;
    SpellEntry const& cleanse = SpellRow(storage, CLEANSE_SPIRIT);

    // A context built outside a cast dispelled nothing, with a target or without: the row continues and casts nothing
    AfterCastContext noTarget(caster, cleanse, 0, NULL, false, 0.0f, 0.0f, 0.0f, 0);
    CHECK_EQ(noTarget.Dispelled(), uint32(0));
    CHECK(registry.Dispatch<AfterCastHook>(CLEANSE_SPIRIT, noTarget).IsContinue());
    AfterCastContext withTarget(caster, cleanse, 0, &target, false, 0.0f, 0.0f, 0.0f, 0);
    CHECK_EQ(withTarget.Dispelled(), uint32(0));
    CHECK(registry.Dispatch<AfterCastHook>(CLEANSE_SPIRIT, withTarget).IsContinue());
    CHECK(caster.Auras().GetSpellAuraHolderMap().empty());
    CHECK(target.Auras().GetSpellAuraHolderMap().empty());
}
