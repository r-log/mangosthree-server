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

/// Tests of spells/classes/shaman/elemental/Feedback.cpp: the after-cast row it registers on Lightning Bolt (403) and
/// Chain Lightning (421), in the game's table too; the cut each rank set gives (the highest held, none without a rank, a
/// rank whose points are no cut); and what the row does for a caster who holds no rank. Scenario 1690 records the
/// cooldown in play.

#include "support/TestHarness.h"
#include "spells/classes/shaman/elemental/Feedback.h"
#include "spells/hooks/AfterCastHook.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "game/spells/classes/shaman/ShamanTestHelpers.h"

#include <cstddef>

using namespace ShamanTests;

namespace
{
    uint32 const LIGHTNING_BOLT = 403;
    uint32 const CHAIN_LIGHTNING = 421;
}

TEST(ShamanFeedback_TheFileHoldsItsAfterCastRowOnBothBoltsInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Shaman::RegisterFeedback(registry), uint32(2));
    CHECK_EQ(registry.Count(), std::size_t(2));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(AfterCastHook::Key), std::size_t(2));
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    for (uint32 spellId : { LIGHTNING_BOLT, CHAIN_LIGHTNING })
    {
        CHECK(registry.Find<AfterCastHook>(spellId) != NULL);
        CHECK(game.Find<AfterCastHook>(spellId) == registry.Find<AfterCastHook>(spellId));
    }
}

TEST(ShamanFeedback_TheCutIsTheHighestRankHeldsPointsAsMillisecondsAndNothingWithNoRank)
{
    // The ranks' own first effects as the client holds them: -1000, -2000 and -3000.
    CHECK_EQ(Shaman::FeedbackCut(true, false, false, -1000, -2000, -3000), uint32(1000));
    CHECK_EQ(Shaman::FeedbackCut(false, true, false, -1000, -2000, -3000), uint32(2000));
    CHECK_EQ(Shaman::FeedbackCut(false, false, true, -1000, -2000, -3000), uint32(3000));
    // Several ranks held: the highest gives it.
    CHECK_EQ(Shaman::FeedbackCut(true, true, false, -1000, -2000, -3000), uint32(2000));
    CHECK_EQ(Shaman::FeedbackCut(true, true, true, -1000, -2000, -3000), uint32(3000));
    CHECK_EQ(Shaman::FeedbackCut(false, false, false, -1000, -2000, -3000), uint32(0));
}

TEST(ShamanFeedback_APointsValueThatIsNoCutCutsNothing)
{
    CHECK_EQ(Shaman::FeedbackCut(true, false, false, 0, -2000, -3000), uint32(0));
    CHECK_EQ(Shaman::FeedbackCut(false, false, true, -1000, -2000, 3000), uint32(0));
}

TEST(ShamanFeedback_ACasterWithNoRankCutsNothingAndTheRowGoesOn)
{
    SpellHandlerRegistry registry;
    Shaman::RegisterFeedback(registry);
    BareCreature shaman;
    shaman.Be(50249, 3);
    for (uint32 spellId : { LIGHTNING_BOLT, CHAIN_LIGHTNING })
    {
        SpellRowStorage spellStorage;
        SpellEntry const& spell = SpellRow(spellStorage, spellId);
        AfterCastContext ctx(shaman, spell, 1, NULL, false, 0.0f, 0.0f, 0.0f, 0);
        CHECK(registry.Dispatch<AfterCastHook>(spellId, ctx).IsContinue());
    }
    CHECK(shaman.Auras().GetSpellAuraHolderMap().empty());
}
