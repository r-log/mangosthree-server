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

/// Tests of spells/classes/paladin/protection/JudgementsOfTheWise.cpp: the file holds no row of its own, and the
/// legacy dummy-proc row of 31878 is gone from the game's table and the golden; the cast-end body casts nothing for a
/// paladin who holds no talent; and the body stands in the list of Judgement's bodies that run for every Judgement
/// used, and in none of the list behind the landed test. The aura, its ten ticks and the Judgement that missed are
/// scenario 2177's: a cast needs a map.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "spells/classes/paladin/protection/JudgementsOfTheWise.h"
#include "spells/classes/paladin/retribution/Judgement.h"
#include "game/spells/classes/paladin/PaladinTestHelpers.h"
#include "spells/handlers/UnitAuraProcHandlerHandlers.h"
#include "spells/hooks/AfterCastHook.h"

#include <cstddef>
#include <utility>
#include <vector>

using namespace PaladinTests;

namespace
{
    // Judgements of the Wise, the talent (Spell.dbc).
    uint32 const kJudgementsOfTheWise = 31878;
}

TEST(PaladinJudgementsOfTheWise_TheFileHoldsNoRowAndTheLegacyDummyProcRowIsGone)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Paladin::RegisterJudgementsOfTheWise(registry), uint32(0));
    CHECK_EQ(registry.Count(), std::size_t(0));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));

    // The talent's label of the paladin's dummy-proc site is gone from the game's table and from the golden, and no
    // hook row stands in its place: Judgement's cast-end row calls the body.
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(game.Find<DummyAuraProcPaladinSite>(kJudgementsOfTheWise) == NULL);
    CHECK(!SpellHandlerGolden::Holds(std::make_pair(uint32(DummyAuraProcPaladinSite::Key), kJudgementsOfTheWise)));
    CHECK(game.Find<AfterCastHook>(kJudgementsOfTheWise) == NULL);
}

TEST(PaladinJudgementsOfTheWise_ThePaladinWithNoTalentCastsNothingForAJudgementThatLandedOrNot)
{
    BareCreature paladin;
    paladin.Be(50249, 2);
    BareCreature camel;
    camel.Be(50249, 3);
    SpellRowStorage storage;

    // a landed Judgement and one that missed: the body casts no 31930 and leaves no aura on either unit
    AfterCastContext landed(paladin, SpellRow(storage, JUDGEMENT), 1, &camel, false, 0.0f, 0.0f, 0.0f, 0);
    Paladin::JudgementsOfTheWiseAfter(landed);
    AfterCastContext missed(paladin, SpellRow(storage, JUDGEMENT), 0, &camel, false, 0.0f, 0.0f, 0.0f, 0);
    Paladin::JudgementsOfTheWiseAfter(missed);
    CHECK(paladin.Auras().GetSpellAuraHolderMap().empty());
    CHECK(camel.Auras().GetSpellAuraHolderMap().empty());
}

TEST(PaladinJudgementsOfTheWise_TheBodyRunsBeforeTheLandedTestAndJudgementsOfTheBoldBehindIt)
{
    // The talent pays for every Judgement used: it is the one body of the list that runs first. The bodies behind the
    // landed test (Judgements of the Bold among them) do not hold it. Each is compared for equality with its function,
    // never for difference: the linker may fold two bodies that compile alike.
    std::vector<Paladin::JudgementAfterCastBody> const& used = Paladin::JudgementUsedBodies();
    CHECK_EQ(used.size(), std::size_t(1));
    CHECK(used[0] == &Paladin::JudgementsOfTheWiseAfter);

    std::vector<Paladin::JudgementAfterCastBody> const& landed = Paladin::JudgementAfterCastBodies();
    CHECK(landed[0] == &Paladin::JudgementsOfTheBoldAfter);
    for (Paladin::JudgementAfterCastBody body : landed)
    {
        CHECK(body != &Paladin::JudgementsOfTheWiseAfter);
    }
}
