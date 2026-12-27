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
#include "spells/classes/hunter/survival/Disengage.h"
#include "spells/handlers/SpellEffectDummyHandlers.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "support/SpellHandlerGolden.h"

#include <utility>

/**
 * @file HunterDisengageTest.cpp
 * @brief The creature spells named Disengage (spells/classes/hunter/survival/Disengage.cpp): their leaps and rows.
 */

TEST(HunterDisengage_EachCreatureSpellHasItsLeap)
{
    CHECK_EQ(Hunter::DisengageLeapOf(57635), uint32(57636));
    CHECK_EQ(Hunter::DisengageLeapOf(61507), uint32(61508));
    CHECK_EQ(Hunter::DisengageLeapOf(781), uint32(0));
    CHECK_EQ(Hunter::DisengageLeapOf(12345), uint32(0));
}

TEST(HunterDisengage_TheRowsAreTheTwoDummies)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Hunter::RegisterDisengage(registry), uint32(2));
    CHECK_EQ(registry.Count(), std::size_t(2));
    for (uint32 spellId : { 57635u, 61507u })
    {
        CHECK(registry.Find<SpellEffectDummyHunterSite>(spellId) != NULL);
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(SpellEffectDummyHunterSite::Key), spellId)));
    }
}
