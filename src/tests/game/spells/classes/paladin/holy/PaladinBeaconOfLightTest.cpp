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

/// Tests of spells/classes/paladin/holy/BeaconOfLight.cpp: the one on-proc row it registers (the area aura 53651), in
/// the game's table and the golden too, and the dummy-proc row it replaces gone from both; the shares of every heal
/// Beacon of Light copies and of the heals it does not; the points of the copy (the aura's percent of the shares of
/// the heal before the healed unit's taken modifiers, whole, cut to the largest int32); and the three spells' stacking.
/// The copies themselves, with the healed unit's modifiers, a crit and a heal absorb, are scenarios 2096 to 2098.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "spells/classes/paladin/holy/BeaconOfLight.h"
#include "spells/data/tables/HealTables.h"
#include "spells/data/tables/StackingTables.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/handlers/UnitAuraProcHandlerHandlers.h"

#include <cstddef>
#include <limits>
#include <utility>

namespace
{
    uint32 const kBeacon = 53563;
    uint32 const kBeaconArea = 53651;
    uint32 const kBeaconHeal = 53652;
}

TEST(PaladinBeaconOfLight_TheFileHoldsTheAreaAurasProcRowInTheGameAndTheGolden)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Paladin::RegisterBeaconOfLight(registry), uint32(1));
    CHECK_EQ(registry.Count(), std::size_t(1));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(OnProcHook::Key), std::size_t(1));
    CHECK(registry.Find<OnProcHook>(kBeaconArea) != NULL);

    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(game.Find<OnProcHook>(kBeaconArea) == registry.Find<OnProcHook>(kBeaconArea));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(OnProcHook::Key), kBeaconArea)));

    // The old dummy-proc body is gone from the game's table and from the golden; the talent's aura and the heal hold
    // no row of this hook.
    CHECK(game.Find<DummyAuraProcPaladinSite>(kBeaconArea) == NULL);
    CHECK(!SpellHandlerGolden::Holds(std::make_pair(uint32(DummyAuraProcPaladinSite::Key), kBeaconArea)));
    CHECK(registry.Find<OnProcHook>(kBeacon) == NULL);
    CHECK(registry.Find<OnProcHook>(kBeaconHeal) == NULL);
}

TEST(PaladinBeaconOfLight_HolyLightCopiesTwoSharesTheFiveOtherNamedHealsOneAndEveryOtherHealNone)
{
    CHECK_EQ(Spells::BeaconShares(635), uint32(2));         // Holy Light
    CHECK_EQ(Spells::BeaconShares(19750), uint32(1));       // Flash of Light
    CHECK_EQ(Spells::BeaconShares(25914), uint32(1));       // Holy Shock's heal
    CHECK_EQ(Spells::BeaconShares(82326), uint32(1));       // Divine Light
    CHECK_EQ(Spells::BeaconShares(85222), uint32(1));       // Light of Dawn
    CHECK_EQ(Spells::BeaconShares(85673), uint32(1));       // Word of Glory

    // Lay on Hands, Holy Radiance's two heals, the heals of Protector of the Innocent and Enlightened Judgements, Holy
    // Shock's cast and the copy itself copy nothing.
    for (uint32 spellId : { 633u, 82327u, 86452u, 94289u, 87188u, 20167u, 20473u, 53652u, 0u })
    {
        CHECK_EQ(Spells::BeaconShares(spellId), uint32(0));
    }
}

TEST(PaladinBeaconOfLight_TheCopyIsTheAurasPercentOfTheSharesOfTheHealBeforeTheTakenModifiers)
{
    CHECK_EQ(Paladin::BeaconCopy(50, 2, 1000), int32(1000));    // Holy Light: all of it
    CHECK_EQ(Paladin::BeaconCopy(50, 1, 1000), int32(500));     // the rest: half
    CHECK_EQ(Paladin::BeaconCopy(50, 1, 1001), int32(500));     // whole points, cut
    CHECK_EQ(Paladin::BeaconCopy(50, 1, 1), int32(0));
    CHECK_EQ(Paladin::BeaconCopy(50, 0, 1000), int32(0));       // a heal that copies nothing
    CHECK_EQ(Paladin::BeaconCopy(50, 1, 0), int32(0));
    CHECK_EQ(Paladin::BeaconCopy(0, 1, 1000), int32(0));        // an aura with no amount
    CHECK_EQ(Paladin::BeaconCopy(-50, 1, 1000), int32(0));

    // The product is worked out in 64 bits and cut to the largest int32.
    uint32 const most = std::numeric_limits<uint32>::max();
    CHECK_EQ(Paladin::BeaconCopy(100, 2, most), std::numeric_limits<int32>::max());
    CHECK_EQ(Paladin::BeaconCopy(50, 1, 4000000000u), int32(2000000000));
}

TEST(PaladinBeaconOfLight_AnyTwoOfTheThreeSpellsStandTogetherTheSameOneTwiceIncluded)
{
    uint32 const ids[] = { kBeacon, kBeaconArea, kBeaconHeal };
    for (uint32 one : ids)
    {
        for (uint32 other : ids)
        {
            CHECK(Spells::PaladinSpellsStack(one, other));
        }
    }

    // A spell outside the set does not stand by this rule, in either order.
    CHECK(!Spells::PaladinSpellsStack(kBeacon, 635));
    CHECK(!Spells::PaladinSpellsStack(635, kBeaconArea));
    CHECK(!Spells::PaladinSpellsStack(kBeaconHeal, 465));
    CHECK(!Spells::PaladinSpellsStack(53564, kBeacon));
}
