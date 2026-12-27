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

/// Tests of the pet talents under hunter/pets/ (Heart of the Phoenix, Carrion Feeder, Growl, Cower, Roar of
/// Sacrifice, Intervene): their rows and their pure parts. The casts need a map: hunter pet scenarios judge them.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "spells/classes/hunter/pets/CarrionFeeder.h"
#include "spells/classes/hunter/pets/Cower.h"
#include "spells/classes/hunter/pets/Growl.h"
#include "spells/classes/hunter/pets/HeartOfThePhoenix.h"
#include "spells/classes/hunter/pets/Intervene.h"
#include "spells/classes/hunter/pets/RoarOfSacrifice.h"
#include "spells/data/tables/CastRuleTables.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/hooks/AuraAmountHook.h"
#include "spells/hooks/CheckCastHook.h"
#include "spells/hooks/DamageTakenHook.h"
#include "spells/hooks/DummyEffectHook.h"
#include "spells/hooks/EffectValueHook.h"

#include <cstddef>
#include <utility>

TEST(HunterPetTalents_TheFilesHoldTheirRows)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Hunter::RegisterHeartOfThePhoenix(registry), uint32(1));
    CHECK_EQ(Hunter::RegisterCarrionFeeder(registry), uint32(2));
    CHECK_EQ(Hunter::RegisterGrowl(registry), uint32(1));
    CHECK_EQ(Hunter::RegisterCower(registry), uint32(1));
    CHECK_EQ(Hunter::RegisterRoarOfSacrifice(registry), uint32(1));
    CHECK_EQ(Hunter::RegisterIntervene(registry), uint32(1));
    CHECK_EQ(registry.Count(), std::size_t(7));
    CHECK(registry.Find<DummyEffectHook>(55709) != NULL);
    CHECK(registry.Find<CheckCastHook>(54044) != NULL);
    CHECK(registry.Find<DummyEffectHook>(54044) != NULL);
    CHECK(registry.Find<EffectValueHook>(2649) != NULL);
    CHECK(registry.Find<AuraAmountHook>(1742) != NULL);
    CHECK(registry.Find<AuraAmountHook>(53476) != NULL);
    CHECK(registry.Find<DamageTakenHook>(53480) != NULL);
    for (std::pair<uint32, uint32> const& key : registry.Keys())
    {
        CHECK(SpellHandlerGolden::Holds(key));
    }
}

TEST(HunterPetTalents_GuardDogAddsItsPercentToGrowlsThreat)
{
    CHECK_EQ(Hunter::GrowlThreat(50, 0), int32(50));
    CHECK_EQ(Hunter::GrowlThreat(50, 10), int32(55));
    CHECK_EQ(Hunter::GrowlThreat(50, 20), int32(60));
}

TEST(HunterPetTalents_ImprovedCowerTakesItsPercentOffTheSlow)
{
    CHECK_EQ(Hunter::CowerSlow(-50, 0), int32(-50));
    CHECK_EQ(Hunter::CowerSlow(-50, -50), int32(-25));
    CHECK_EQ(Hunter::CowerSlow(-50, -100), int32(0));
}

TEST(HunterPetTalents_TheSharesOfRoarAndIntervene)
{
    CHECK_EQ(Hunter::RoarShare(1000, 20), uint32(200));
    CHECK_EQ(Hunter::RoarShare(4, 20), uint32(0));
    CHECK_EQ(Hunter::RoarShare(1000, 0), uint32(0));
    CHECK_EQ(Hunter::InterveneAbsorb(10000, 50), int32(5000));
}

TEST(HunterPetTalents_HeartOfThePhoenixRevivesAtOnce)
{
    CHECK(IsOverloadIgnoringCastTime(54114));
}
