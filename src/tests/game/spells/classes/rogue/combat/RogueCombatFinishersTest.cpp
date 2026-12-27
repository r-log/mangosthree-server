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
#include "spells/classes/rogue/combat/RestlessBlades.h"
#include "spells/classes/rogue/combat/RevealingStrike.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/DamageDoneHook.h"
#include "spells/hooks/OnProcHook.h"
#include "support/SpellHandlerGolden.h"

#include <utility>

/**
 * @file RogueCombatFinishersTest.cpp
 * @brief Revealing Strike and Restless Blades (spells/classes/rogue/combat): their leaves and their rows.
 */

TEST(RogueCombatFinishers_RevealingStrikeHelpsSixFinishers)
{
    for (uint32 spell : { 408u, 1943u, 2098u, 8647u, 26679u, 32645u })
    {
        CHECK(Rogue::IsRevealedFinisher(spell));
    }
    for (uint32 spell : { 1752u, 5171u, 8680u, 73651u, 84617u })
    {
        CHECK(!Rogue::IsRevealedFinisher(spell));
    }
}

TEST(RogueCombatFinishers_RevealingStrikeKeepsTheLimitOfAStunBetweenPlayers)
{
    CHECK_EQ(Rogue::RevealedExtraMs(6000, 35, 0), 2100);
    CHECK_EQ(Rogue::RevealedExtraMs(6000, 35, 8000), 2000);
    CHECK_EQ(Rogue::RevealedExtraMs(3000, 35, 8000), 1050);     // after one diminishing step
    CHECK_EQ(Rogue::RevealedExtraMs(8000, 45, 8000), 0);
    CHECK_EQ(Rogue::RevealedExtraMs(6000, 0, 8000), 0);
}

TEST(RogueCombatFinishers_RestlessBladesCountsTheDamagingFour)
{
    for (uint32 spell : { 1943u, 2098u, 26679u, 32645u })
    {
        CHECK(Rogue::IsDamagingFinisher(spell));
    }
    for (uint32 spell : { 408u, 5171u, 8647u, 73651u, 84617u })
    {
        CHECK(!Rogue::IsDamagingFinisher(spell));
    }
}

TEST(RogueCombatFinishers_RestlessBladesCutsForEachPoint)
{
    CHECK_EQ(Rogue::RestlessCut(1000, 0), uint32(0));
    CHECK_EQ(Rogue::RestlessCut(1000, 5), uint32(5000));
    CHECK_EQ(Rogue::RestlessCut(2000, 5), uint32(10000));
    CHECK_EQ(Rogue::RestlessCut(-1000, 5), uint32(0));
}

TEST(RogueCombatFinishers_HaveTheirRows)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Rogue::RegisterRevealingStrike(registry), uint32(7));
    CHECK_EQ(Rogue::RegisterRestlessBlades(registry), uint32(4));
    CHECK_EQ(registry.Count(), std::size_t(11));

    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    for (uint32 spell : { 1943u, 2098u, 26679u, 32645u })
    {
        CHECK(game.Find<DamageDoneHook>(spell) != NULL);
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(DamageDoneHook::Key), spell)));
    }
    for (uint32 spell : { 408u, 8647u })
    {
        CHECK(game.Find<AuraApplyHook>(spell) != NULL);
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AuraApplyHook::Key), spell)));
    }
    CHECK(game.Find<CheckProcHook>(84617) != NULL);
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(CheckProcHook::Key), uint32(84617))));
    for (uint32 spell : { 79095u, 79096u })
    {
        CHECK(game.Find<CheckProcHook>(spell) != NULL);
        CHECK(game.Find<OnProcHook>(spell) != NULL);
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(CheckProcHook::Key), spell)));
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(OnProcHook::Key), spell)));
    }
}
