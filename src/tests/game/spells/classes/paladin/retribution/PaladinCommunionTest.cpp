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

/// Tests of spells/classes/paladin/retribution/Communion.cpp: the file registers no row (its body is called by
/// Judgement's cast-end row), and the body casts nothing for a paladin who holds no Communion. Replenishment on the
/// party and the +2 and +3 percent of the talent's modifier auras are scenario 2069's: a cast needs a map.

#include "support/TestHarness.h"
#include "spells/classes/paladin/retribution/Communion.h"
#include "game/spells/classes/paladin/PaladinTestHelpers.h"
#include "spells/hooks/AfterCastHook.h"
#include "spells/hooks/AuraAmountHook.h"

#include <cstddef>

using namespace PaladinTests;

TEST(PaladinCommunion_TheFileRegistersNoRowAndTheGameHoldsNoneOfTheTalents)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Paladin::RegisterCommunion(registry), uint32(0));
    CHECK_EQ(registry.Count(), std::size_t(0));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));

    // Communion (31876) and Replenishment (57669) hold no cast-end row of their own: Judgement's row calls the body.
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    for (uint32 spellId : { 31876u, 57669u })
    {
        CHECK(game.Find<AfterCastHook>(spellId) == NULL);
        CHECK(game.Find<AuraAmountHook>(spellId) == NULL);
    }
}

TEST(PaladinCommunion_ThePaladinWithNoCommunionCastsNothing)
{
    BareCreature paladin;
    paladin.Be(50249, 2);
    BareCreature camel;
    camel.Be(50249, 3);
    SpellRowStorage storage;

    AfterCastContext ctx(paladin, SpellRow(storage, JUDGEMENT), 1, &camel, false, 0.0f, 0.0f, 0.0f, 0);
    Paladin::CommunionAfter(ctx);
    CHECK(paladin.Auras().GetSpellAuraHolderMap().empty());
    CHECK(camel.Auras().GetSpellAuraHolderMap().empty());
}
