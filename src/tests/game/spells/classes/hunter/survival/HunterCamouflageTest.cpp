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

/// Tests of hunter/survival/Camouflage.cpp: the rows it registers. The hiding itself is the harness scenarios' to prove.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "spells/classes/hunter/Hunter.h"
#include "spells/classes/hunter/survival/Camouflage.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/hooks/AuraRemoveHook.h"
#include "spells/hooks/DummyEffectHook.h"
#include "spells/hooks/PeriodicTickHook.h"

#include <cstddef>
#include <utility>

TEST(HunterCamouflage_TheFileHoldsTheCastTheWatchAndTheEndInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Hunter::RegisterCamouflage(registry), uint32(3));
    CHECK_EQ(registry.Count(), std::size_t(3));
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(registry.Find<DummyEffectHook>(Hunter::CAMOUFLAGE) != NULL);
    CHECK(game.Find<DummyEffectHook>(Hunter::CAMOUFLAGE) == registry.Find<DummyEffectHook>(Hunter::CAMOUFLAGE));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(DummyEffectHook::Key), Hunter::CAMOUFLAGE)));
    CHECK(registry.Find<AuraRemoveHook>(Hunter::CAMOUFLAGE_HIDDEN) != NULL);
    CHECK(game.Find<AuraRemoveHook>(Hunter::CAMOUFLAGE_HIDDEN) ==
          registry.Find<AuraRemoveHook>(Hunter::CAMOUFLAGE_HIDDEN));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AuraRemoveHook::Key), Hunter::CAMOUFLAGE_HIDDEN)));
    CHECK(registry.Find<PeriodicTickHook>(Hunter::CAMOUFLAGE_WATCH) != NULL);
    CHECK(game.Find<PeriodicTickHook>(Hunter::CAMOUFLAGE_WATCH) ==
          registry.Find<PeriodicTickHook>(Hunter::CAMOUFLAGE_WATCH));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(PeriodicTickHook::Key), Hunter::CAMOUFLAGE_WATCH)));
}
