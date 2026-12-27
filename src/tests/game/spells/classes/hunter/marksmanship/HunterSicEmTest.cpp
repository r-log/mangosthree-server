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
#include "spells/data/SpellMgr.h"
#include "spells/classes/hunter/marksmanship/SicEm.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/OnProcHook.h"

#include <cstddef>
#include <utility>

/**
 * @file HunterSicEmTest.cpp
 * @brief Sic 'Em! (spells/classes/hunter/marksmanship/SicEm.cpp): its rows and the events that start it.
 */

TEST(HunterSicEm_BothRanksHaveTheirRows)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Hunter::RegisterSicEm(registry), uint32(4));
    CHECK_EQ(registry.Count(), std::size_t(4));
    for (uint32 spellId : { 83340u, 83356u })
    {
        CHECK(SpellHandlerRegistry::Game().Find<CheckProcHook>(spellId) != NULL);
        CHECK(SpellHandlerRegistry::Game().Find<OnProcHook>(spellId) != NULL);
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(CheckProcHook::Key), spellId)));
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(OnProcHook::Key), spellId)));
    }
}

TEST(HunterSicEm_ACriticalOfThreeShotsStartsIt)
{
    for (uint32 spellId : { 3044u, 19434u, 82928u, 53301u })
    {
        CHECK(Hunter::SicEmStarts(spellId, PROC_EX_CRITICAL_HIT));
        CHECK(!Hunter::SicEmStarts(spellId, PROC_EX_NORMAL_HIT));
    }
    CHECK(!Hunter::SicEmStarts(56641, PROC_EX_CRITICAL_HIT));   // Steady Shot
}
