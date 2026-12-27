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
#include "spells/classes/hunter/survival/SniperTraining.h"
#include "spells/data/tables/AuraRuleTables.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/hooks/PeriodicTickHook.h"
#include "support/SpellHandlerGolden.h"

#include <utility>

/**
 * @file HunterSniperTrainingTest.cpp
 * @brief Sniper Training (spells/classes/hunter/survival/SniperTraining.cpp): when its buff is due, its rows, and
 * the effect of Essence of the Viper the server does not count.
 */

TEST(HunterSniperTraining_DueAfterTheSecondsAndThenEveryFive)
{
    for (int32 stood = 0; stood <= 17; ++stood)
    {
        CHECK_EQ(Hunter::SniperTrainingIsDue(stood, 6), stood == 6 || stood == 11 || stood == 16);
    }
}

TEST(HunterSniperTraining_TheRowsAreTheThreeRanks)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Hunter::RegisterSniperTraining(registry), uint32(3));
    CHECK_EQ(registry.Count(), std::size_t(3));
    for (uint32 spellId : { 53302u, 53303u, 53304u })
    {
        CHECK(registry.Find<PeriodicTickHook>(spellId) != NULL);
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(PeriodicTickHook::Key), spellId)));
    }
}

TEST(HunterSniperTraining_EssenceOfTheVipersTrapModifierIsForTheTextsAlone)
{
    CHECK(MasteryEffectIsText(76658, 2));
    CHECK(!MasteryEffectIsText(76658, 0));
    CHECK(!MasteryEffectIsText(76657, 2));
}
