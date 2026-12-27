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
#include "spells/classes/rogue/assassination/Envenom.h"
#include "spells/classes/rogue/assassination/Eviscerate.h"
#include "spells/classes/rogue/assassination/Rupture.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/hooks/AuraAmountHook.h"
#include "spells/hooks/EffectValueHook.h"
#include "support/SpellHandlerGolden.h"

#include <utility>

/**
 * @file RogueFinishersTest.cpp
 * @brief Eviscerate, Envenom and Rupture (spells/classes/rogue/assassination): their leaves and their rows.
 */

TEST(RogueFinishers_EviscerateTakesAttackPowerForEachPoint)
{
    CHECK_EQ(Rogue::EviscerateAttackPowerPart(100000.0f, 0), 0);
    CHECK_EQ(Rogue::EviscerateAttackPowerPart(100000.0f, 1), 9100);
    CHECK_EQ(Rogue::EviscerateAttackPowerPart(100000.0f, 5), 45500);
    CHECK_EQ(Rogue::EviscerateAttackPowerPart(0.0f, 5), 0);
}

TEST(RogueFinishers_EnvenomGrowsWithTheDoses)
{
    CHECK_EQ(Rogue::EnvenomDamage(240, 10000.0f, 0), 240);
    CHECK_EQ(Rogue::EnvenomDamage(240, 10000.0f, 1), 1140);
    CHECK_EQ(Rogue::EnvenomDamage(240, 10000.0f, 5), 5700);
    CHECK_EQ(Rogue::EnvenomDamage(240, 0.0f, 5), 1200);
}

TEST(RogueFinishers_RuptureTakesItsShareByPoints)
{
    CHECK_EQ(Rogue::RuptureAttackPowerShare(0), 0.0f);
    CHECK_EQ(Rogue::RuptureAttackPowerShare(1), 0.015f);
    CHECK_EQ(Rogue::RuptureAttackPowerShare(2), 0.024f);
    CHECK_EQ(Rogue::RuptureAttackPowerShare(3), 0.03f);
    CHECK_EQ(Rogue::RuptureAttackPowerShare(4), 0.03428571f);
    CHECK_EQ(Rogue::RuptureAttackPowerShare(5), 0.0375f);
    CHECK_EQ(Rogue::RuptureAttackPowerShare(6), 0.0375f);
}

TEST(RogueFinishers_HaveTheirRows)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Rogue::RegisterEviscerate(registry), uint32(1));
    CHECK_EQ(Rogue::RegisterEnvenom(registry), uint32(1));
    CHECK_EQ(Rogue::RegisterRupture(registry), uint32(1));
    CHECK_EQ(registry.Count(), std::size_t(3));

    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(game.Find<EffectValueHook>(2098) != NULL);
    CHECK(game.Find<EffectValueHook>(32645) != NULL);
    CHECK(game.Find<AuraAmountHook>(1943) != NULL);
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(EffectValueHook::Key), uint32(2098))));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(EffectValueHook::Key), uint32(32645))));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AuraAmountHook::Key), uint32(1943))));
}
