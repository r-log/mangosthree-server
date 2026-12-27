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

#include "support/TestHarness.h"
#include "spells/classes/hunter/beast_mastery/KillCommand.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/hooks/AfterCastHook.h"
#include "spells/hooks/CheckCastHook.h"
#include "spells/hooks/CritChanceHook.h"
#include "spells/hooks/DummyEffectHook.h"
#include "spells/hooks/EffectValueHook.h"
#include "support/SpellHandlerGolden.h"

#include <utility>

/**
 * @file HunterKillCommandTest.cpp
 * @brief Kill Command (spells/classes/hunter/beast_mastery/KillCommand.cpp): its rows and leaves.
 */

TEST(HunterKillCommand_ThePetThatCannotStrikeIsRefusedInOrder)
{
    // no pet wins over everything
    CHECK(Hunter::KillCommandRefusal(false, false, false, false) == SPELL_FAILED_NO_PET);
    CHECK(Hunter::KillCommandRefusal(false, true, true, true) == SPELL_FAILED_NO_PET);
    CHECK(Hunter::KillCommandRefusal(true, false, false, false) == SPELL_FAILED_BAD_IMPLICIT_TARGETS);
    CHECK(Hunter::KillCommandRefusal(true, true, false, false) == SPELL_FAILED_OUT_OF_RANGE);
    CHECK(Hunter::KillCommandRefusal(true, true, true, false) == SPELL_FAILED_CANT_DO_THAT_RIGHT_NOW);
    CHECK(Hunter::KillCommandRefusal(true, true, true, true) == SPELL_CAST_OK);
}

TEST(HunterKillCommand_TheBlowAddsItsShareOfRangedPower)
{
    CHECK_EQ(Hunter::KillCommandValue(849, 10000.0f), int32(6009));
    CHECK_EQ(Hunter::KillCommandValue(996, 10000.0f), int32(6156));
    CHECK_EQ(Hunter::KillCommandValue(849, 9999.0f), int32(6008));
    CHECK_EQ(Hunter::KillCommandValue(849, 0.0f), int32(849));
}

TEST(HunterKillCommand_ItsRowsAreInTheGameTable)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Hunter::RegisterKillCommand(registry), uint32(5));
    CHECK_EQ(registry.Count(), std::size_t(5));

    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(game.Find<CheckCastHook>(34026) == registry.Find<CheckCastHook>(34026));
    CHECK(game.Find<DummyEffectHook>(34026) == registry.Find<DummyEffectHook>(34026));
    CHECK(game.Find<EffectValueHook>(83381) == registry.Find<EffectValueHook>(83381));
    CHECK(game.Find<CritChanceHook>(83381) == registry.Find<CritChanceHook>(83381));
    CHECK(game.Find<AfterCastHook>(34026) == registry.Find<AfterCastHook>(34026));

    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(CheckCastHook::Key), 34026u)));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(DummyEffectHook::Key), 34026u)));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(EffectValueHook::Key), 83381u)));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(CritChanceHook::Key), 83381u)));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AfterCastHook::Key), 34026u)));
}
