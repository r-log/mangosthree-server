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

/// Tests of deathknight/blood/Pestilence.cpp: its one dummy-effect row and the copy's tick.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "spells/classes/deathknight/blood/Pestilence.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/hooks/DummyEffectHook.h"

#include <cstddef>
#include <utility>

TEST(DeathKnightPestilence_TheFileHoldsItsRowsInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(DeathKnight::RegisterPestilence(registry), uint32(1));
    CHECK_EQ(registry.Count(), std::size_t(1));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(DummyEffectHook::Key), std::size_t(1));
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    for (uint32 spellId : { 50842u })
    {
        CHECK(registry.Find<DummyEffectHook>(spellId) != NULL);
        CHECK(game.Find<DummyEffectHook>(spellId) == registry.Find<DummyEffectHook>(spellId));
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(DummyEffectHook::Key), spellId)));
    }
}

TEST(DeathKnightPestilence_TheCopyIsTheSourcesShare)
{
    CHECK_EQ(DeathKnight::PestilenceCopyAmount(550, 50), int32(275));
    CHECK_EQ(DeathKnight::PestilenceCopyAmount(91, 50), int32(45));
    CHECK_EQ(DeathKnight::PestilenceCopyAmount(550, 100), int32(550));
}

TEST(DeathKnightPestilence_OnlyAHigherTickStays)
{
    CHECK(!DeathKnight::PestilenceReplaces(550, 275));
    CHECK(DeathKnight::PestilenceReplaces(275, 275));
    CHECK(DeathKnight::PestilenceReplaces(200, 275));
}
