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

/// Tests of deathknight/pets/RaiseDead.cpp: Raise Dead's dummy and cast check rows and Master of Ghouls' removal row,
/// each in the game's table and the golden, and the guardian ghoul's AI in the creature AI registry. The summons and the
/// ghoul's fight need a map: scenarios of the death knight's campaign judge them.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "spells/classes/deathknight/pets/RaiseDead.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/hooks/AuraRemoveHook.h"
#include "spells/hooks/CheckCastHook.h"
#include "spells/hooks/DummyEffectHook.h"
#include "ai/CreatureAI.h"

#include <cstddef>
#include <utility>

TEST(DeathKnightRaiseDead_TheFileHoldsItsThreeRowsInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(DeathKnight::RegisterRaiseDead(registry), uint32(3));
    CHECK_EQ(registry.Count(), std::size_t(3));
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(registry.Find<DummyEffectHook>(46584) != NULL);
    CHECK(game.Find<DummyEffectHook>(46584) == registry.Find<DummyEffectHook>(46584));
    CHECK(game.Find<CheckCastHook>(46584) == registry.Find<CheckCastHook>(46584));
    CHECK(game.Find<AuraRemoveHook>(52143) == registry.Find<AuraRemoveHook>(52143));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(DummyEffectHook::Key), uint32(46584))));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(CheckCastHook::Key), uint32(46584))));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AuraRemoveHook::Key), uint32(52143))));
}

TEST(DeathKnightRaiseDead_MasterOfGhoulsIsLostUnlessRecastOrTakenDownAtLogout)
{
    // Unlearnt at a change of specialization or a talent reset, or removed by its spell.
    CHECK(DeathKnight::MasterOfGhoulsLost(AURA_REMOVE_BY_DEFAULT));
    CHECK(DeathKnight::MasterOfGhoulsLost(AURA_REMOVE_BY_CANCEL));
    // Its own recast, and the auras taken down as the player is deleted.
    CHECK(!DeathKnight::MasterOfGhoulsLost(AURA_REMOVE_BY_STACK));
    CHECK(!DeathKnight::MasterOfGhoulsLost(AURA_REMOVE_BY_DELETE));
}

TEST(DeathKnightRaiseDead_TheGuardianGhoulsAIIsRegisteredByName)
{
    SpellHandlerRegistry registry;
    DeathKnight::RegisterRaiseDead(registry);
    CHECK_STR(DeathKnight::GHOUL_GUARDIAN_AI, "DeathKnightGhoulAI");
    CHECK(CreatureAIRepository::Instance().HasItem(DeathKnight::GHOUL_GUARDIAN_AI));
}
