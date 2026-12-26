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

/// Tests of deathknight/unholy/ResilientInfection.cpp: its row, which removals it answers and the rune it readies.
/// The dispel of a disease on a unit is the harness scenario's to prove (Frost Fever's half is BrittleBones.cpp's row).

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "spells/classes/deathknight/unholy/ResilientInfection.h"
#include "entities/player/spells/RuneMgr.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/hooks/AuraRemoveHook.h"

#include <cstddef>
#include <utility>

TEST(DeathKnightResilientInfection_TheFileHoldsBloodPlaguesRemovalInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(DeathKnight::RegisterResilientInfection(registry), uint32(1));
    CHECK_EQ(registry.Count(), std::size_t(1));
    CHECK(registry.Find<AuraRemoveHook>(55078) != NULL);
    CHECK(SpellHandlerRegistry::Game().Find<AuraRemoveHook>(55078) == registry.Find<AuraRemoveHook>(55078));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AuraRemoveHook::Key), uint32(55078))));
}

TEST(DeathKnightResilientInfection_OnlyAHostileDispelIsAnswered)
{
    CHECK(DeathKnight::DispelAnswers(AURA_REMOVE_BY_DISPEL, true));
    CHECK(!DeathKnight::DispelAnswers(AURA_REMOVE_BY_DISPEL, false));
    for (AuraRemoveMode mode : { AURA_REMOVE_BY_DEFAULT, AURA_REMOVE_BY_STACK, AURA_REMOVE_BY_CANCEL,
                                 AURA_REMOVE_BY_EXPIRE, AURA_REMOVE_BY_DEATH, AURA_REMOVE_BY_DELETE })
    {
        CHECK(!DeathKnight::DispelAnswers(mode, true));
    }
}

TEST(DeathKnightResilientInfection_TheRuneReadiedIsOneOfTheCurrentTypeOnCooldown)
{
    RuneMgr runes;
    runes.Init(CLASS_DEATH_KNIGHT, [](uint32, float) {});
    for (uint8 i = 0; i < MAX_RUNES; ++i)
    {
        runes.SetRuneCooldown(i, 5000);
    }
    runes.SetCurrentRune(2, RUNE_DEATH);                        // an unholy place turned: not an unholy rune

    CHECK_EQ(int(runes.ReadyRunes(RUNE_UNHOLY, 1)), 0x08);
    CHECK_EQ(int(runes.ReadyRunes(RUNE_UNHOLY, 1)), 0);
    CHECK_EQ(int(runes.ReadyRunes(RUNE_FROST, 1)), 0x10);
    CHECK_EQ(int(runes.GetRunesState()), 0x18);
}
