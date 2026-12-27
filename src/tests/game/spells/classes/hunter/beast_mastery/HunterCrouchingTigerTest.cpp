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

/// Tests of hunter/beast_mastery/CrouchingTiger.cpp: which effect a taken hit works through, and its two rows. The
/// cuts themselves need a map: the scenario hunter-crouching-tiger judges them.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "spells/classes/hunter/beast_mastery/CrouchingTiger.h"
#include "spells/data/SpellMgr.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/hooks/OnProcHook.h"

#include <cstddef>
#include <utility>

TEST(HunterCrouchingTiger_MeleeHitsWorkThroughTheFirstEffectAndTheOthersThroughTheSecond)
{
    CHECK(Hunter::CrouchingTigerEffect(PROC_FLAG_TAKEN_MELEE_HIT) == EFFECT_INDEX_0);
    CHECK(Hunter::CrouchingTigerEffect(PROC_FLAG_TAKEN_MELEE_SPELL_HIT) == EFFECT_INDEX_0);
    CHECK(Hunter::CrouchingTigerEffect(PROC_FLAG_TAKEN_RANGED_HIT) == EFFECT_INDEX_1);
    CHECK(Hunter::CrouchingTigerEffect(PROC_FLAG_TAKEN_RANGED_SPELL_HIT) == EFFECT_INDEX_1);
    CHECK(Hunter::CrouchingTigerEffect(PROC_FLAG_TAKEN_NEGATIVE_SPELL_HIT) == EFFECT_INDEX_1);
}

TEST(HunterCrouchingTiger_TheFileHoldsTheProcOfBothRanks)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Hunter::RegisterCrouchingTiger(registry), uint32(2));
    CHECK_EQ(registry.Count(), std::size_t(2));
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    for (uint32 spellId : { 82898u, 82899u })
    {
        CHECK(game.Find<OnProcHook>(spellId) == registry.Find<OnProcHook>(spellId));
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(OnProcHook::Key), spellId)));
    }
}
