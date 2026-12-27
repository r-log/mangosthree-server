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

/// Tests of hunter/survival/Deterrence.cpp: the Launch row and the AuraRemove row it registers, in the game's table and
/// the golden too.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "spells/classes/hunter/survival/Deterrence.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/hooks/AuraRemoveHook.h"
#include "spells/hooks/LaunchHook.h"

#include <cstddef>
#include <utility>

TEST(HunterDeterrence_TheFileHoldsALaunchAndAnAuraRemoveRowInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Hunter::RegisterDeterrence(registry), uint32(2));
    CHECK_EQ(registry.Count(), std::size_t(2));
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(registry.Find<LaunchHook>(Hunter::DETERRENCE) != NULL);
    CHECK(registry.Find<AuraRemoveHook>(Hunter::DETERRENCE) != NULL);
    CHECK(game.Find<LaunchHook>(Hunter::DETERRENCE) == registry.Find<LaunchHook>(Hunter::DETERRENCE));
    CHECK(game.Find<AuraRemoveHook>(Hunter::DETERRENCE) == registry.Find<AuraRemoveHook>(Hunter::DETERRENCE));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(LaunchHook::Key), Hunter::DETERRENCE)));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AuraRemoveHook::Key), Hunter::DETERRENCE)));
}
