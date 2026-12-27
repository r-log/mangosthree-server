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
#include "spells/classes/rogue/subtlety/CheatDeath.h"
#include "spells/classes/rogue/subtlety/Preparation.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/hooks/DummyEffectHook.h"
#include "support/SpellHandlerGolden.h"

#include <utility>

/**
 * @file RoguePreparationTest.cpp
 * @brief The spells Preparation ends the cooldown of, and the dummy effects of Preparation and Cheat Death.
 */

TEST(RoguePreparation_SprintVanishAndShadowstepAlways)
{
    for (uint32 spellId : { 2983u, 1856u, 36554u })
    {
        CHECK(Rogue::PreparationResets(spellId, false));
        CHECK(Rogue::PreparationResets(spellId, true));
    }
}

TEST(RoguePreparation_KickDismantleAndSmokeBombOnlyWithTheGlyph)
{
    for (uint32 spellId : { 1766u, 51722u, 76577u })
    {
        CHECK(!Rogue::PreparationResets(spellId, false));
        CHECK(Rogue::PreparationResets(spellId, true));
    }
}

TEST(RoguePreparation_NeitherEvasionColdBloodPremeditationNorItself)
{
    for (uint32 spellId : { 5277u, 14177u, 14183u, 14185u })
    {
        CHECK(!Rogue::PreparationResets(spellId, false));
        CHECK(!Rogue::PreparationResets(spellId, true));
    }
}

TEST(RoguePreparation_PreparationAndCheatDeathHaveTheirRows)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Rogue::RegisterPreparation(registry), uint32(1));
    CHECK_EQ(Rogue::RegisterCheatDeath(registry), uint32(1));
    CHECK_EQ(registry.Count(), std::size_t(2));
    for (uint32 spellId : { 14185u, 31231u })
    {
        CHECK(SpellHandlerRegistry::Game().Find<DummyEffectHook>(spellId) != NULL);
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(DummyEffectHook::Key), spellId)));
    }
}
