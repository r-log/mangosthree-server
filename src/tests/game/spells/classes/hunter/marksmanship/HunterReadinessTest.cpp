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
#include "support/SpellHandlerGolden.h"
#include "data/dbc/DBCStores.h"
#include "spells/classes/hunter/marksmanship/Readiness.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/hooks/DummyEffectHook.h"

#include <cstddef>
#include <utility>

/**
 * @file HunterReadinessTest.cpp
 * @brief Readiness (spells/classes/hunter/marksmanship/Readiness.cpp): its row and the cooldowns it ends.
 */

TEST(HunterReadiness_TheSpellHasItsRow)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Hunter::RegisterReadiness(registry), uint32(1));
    CHECK_EQ(registry.Count(), std::size_t(1));
    CHECK(SpellHandlerRegistry::Game().Find<DummyEffectHook>(23989) != NULL);
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(DummyEffectHook::Key), uint32(23989))));
}

TEST(HunterReadiness_ItSparesItselfAndBestialWrath)
{
    CHECK(Hunter::ReadinessResets(3045, SPELLFAMILY_HUNTER, 300000));     // Rapid Fire
    CHECK(!Hunter::ReadinessResets(23989, SPELLFAMILY_HUNTER, 180000));
    CHECK(!Hunter::ReadinessResets(19574, SPELLFAMILY_HUNTER, 120000));
    CHECK(!Hunter::ReadinessResets(3044, SPELLFAMILY_HUNTER, 0));         // no recovery time
    CHECK(!Hunter::ReadinessResets(11958, SPELLFAMILY_MAGE, 480000));
}
