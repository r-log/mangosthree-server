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
#include "spells/classes/druid/feral/FrenziedRegeneration.h"
#include "spells/classes/druid/feral/MassRegeneration.h"
#include "spells/data/tables/StackingTables.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/EffectValueHook.h"
#include "spells/hooks/SelectTargetsHook.h"
#include "support/SpellHandlerGolden.h"

#include <utility>

/**
 * @file DruidMassRegenerationTest.cpp
 * @brief Mass Regeneration (spells/classes/druid/feral/MassRegeneration.cpp): its rows, the time in Bear Form, the
 * raid's heal and its place beside the auras of its icon.
 */

TEST(DruidMassRegeneration_FourRowsOfTheFormTheShareAndItsHeal)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Druid::RegisterMassRegeneration(registry), uint32(4));
    CHECK_EQ(registry.Count(), std::size_t(4));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AuraApplyHook::Key), uint32(1178))));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(SelectTargetsHook::Key), uint32(105737))));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(SelectTargetsHook::Key), uint32(105739))));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(EffectValueHook::Key), uint32(105739))));
}

TEST(DruidMassRegeneration_FifteenSecondsInTheFormShareIt)
{
    CHECK(!Druid::LongEnoughInForm(1000, 1014, 15));
    CHECK(Druid::LongEnoughInForm(1000, 1015, 15));
    CHECK(Druid::LongEnoughInForm(1000, 1016, 15));
    // a form entered after the aura began, as when he leaves Bear Form and enters it again
    CHECK(!Druid::LongEnoughInForm(1030, 1000, 15));
}

// The share's own reckoning, before the heal is halved (scenario 2523 reads the heal).
TEST(DruidMassRegeneration_TheShareReckonsFifteenHundredthsOfAPercentForEachRage)
{
    CHECK_EQ(Druid::FrenziedHeal(115000, 100, 15), int32(1725));
}

TEST(DruidMassRegeneration_ItStandsBesideTheAurasOfItsIcon)
{
    CHECK(Spells::StandsBesideIconMates(105737));
}
