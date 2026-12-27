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

/// Tests of hunter/pets/OwnerPowerShare.cpp: its rows and the part of the hunter's ranged attack power. The casts need
/// a map: the hunter pet scenarios judge them.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "spells/classes/hunter/pets/OwnerPowerShare.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/hooks/AuraAmountHook.h"
#include "spells/hooks/EffectValueHook.h"

#include <cstddef>
#include <utility>

TEST(HunterOwnerPowerShare_TheFileHoldsFiveValueRowsAndOneAmountRow)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Hunter::RegisterOwnerPowerShare(registry), uint32(6));
    CHECK_EQ(registry.Count(), std::size_t(6));
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    for (uint32 spellId : { 53508u, 63900u, 90361u, 95714u, 95725u })
    {
        CHECK(registry.Find<EffectValueHook>(spellId) != NULL);
        CHECK(game.Find<EffectValueHook>(spellId) == registry.Find<EffectValueHook>(spellId));
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(EffectValueHook::Key), spellId)));
    }
    CHECK(registry.Find<AuraAmountHook>(90361) != NULL);
    CHECK(game.Find<AuraAmountHook>(90361) == registry.Find<AuraAmountHook>(90361));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AuraAmountHook::Key), 90361u)));
}

TEST(HunterOwnerPowerShare_ThePartOfTheHuntersPower)
{
    CHECK_EQ(Hunter::OwnerPowerPart(0.08f, 10000.0f, 1.0f), int32(800));
    CHECK_EQ(Hunter::OwnerPowerPart(0.08f, 10000.0f, 1.25f), int32(1000));
    CHECK_EQ(Hunter::OwnerPowerPart(0.08f, 0.0f, 1.0f), int32(0));
}
