/**
 * MaNGOS is a full featured server for World of Warcraft, supporting
 * the following clients: 1.12.x, 2.4.3, 3.3.5a, 4.3.4a and 5.4.8
 *
 * Copyright (C) 2005-2026 MaNGOS <https://getmangos.eu>
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program. If not, see <https://www.gnu.org/licenses/>.
 *
 * World of Warcraft, and all World of Warcraft or Warcraft art, images,
 * and lore are copyrighted by Blizzard Entertainment, Inc.
 */

/// The groups of one raid buff or debuff given by several classes (Spells::RaidEffectGroup) and the physical
/// vulnerability debuffs whose percent counts once (Spells::TakenPercentCountsOnce).

#include "support/TestHarness.h"

#include "spells/data/tables/StackingTables.h"

TEST(RaidEffectGroup_EachClasssSpellIsInItsEffectsGroup)
{
    CHECK_EQ(Spells::RaidEffectGroup(53290), Spells::RaidEffectGroup(8515));
    CHECK_EQ(Spells::RaidEffectGroup(55610), Spells::RaidEffectGroup(8515));
    CHECK_EQ(Spells::RaidEffectGroup(53138), Spells::RaidEffectGroup(19506));
    CHECK_EQ(Spells::RaidEffectGroup(53137), Spells::RaidEffectGroup(19506));
    CHECK_EQ(Spells::RaidEffectGroup(30802), Spells::RaidEffectGroup(19506));
    CHECK_EQ(Spells::RaidEffectGroup(79101), Spells::RaidEffectGroup(30808));
    CHECK_EQ(Spells::RaidEffectGroup(58567), Spells::RaidEffectGroup(8647));
    CHECK_EQ(Spells::RaidEffectGroup(91565), Spells::RaidEffectGroup(95467));
    CHECK_EQ(Spells::RaidEffectGroup(81130), Spells::RaidEffectGroup(99));
    CHECK_EQ(Spells::RaidEffectGroup(1160), Spells::RaidEffectGroup(702));
    CHECK_EQ(Spells::RaidEffectGroup(86105), Spells::RaidEffectGroup(1490));
    CHECK(Spells::RaidEffectGroup(8515) != 0);
    CHECK(Spells::RaidEffectGroup(8515) != Spells::RaidEffectGroup(19506));
    CHECK(Spells::RaidEffectGroup(58567) != Spells::RaidEffectGroup(99));
    // Bloodlust, Heroism, Time Warp, Ancient Hysteria and Unholy Frenzy: one haste
    for (uint32 spell : { 2825u, 32182u, 80353u, 90355u })
    {
        CHECK_EQ(Spells::RaidEffectGroup(spell), Spells::RaidEffectGroup(49016));
    }
    CHECK(Spells::RaidEffectGroup(49016) != 0);
    CHECK(Spells::RaidEffectGroup(49016) != Spells::RaidEffectGroup(8515));
    for (uint32 spell : { 48265u, 50887u })                 // Unholy Presence and Icy Talons still multiply
    {
        CHECK_EQ(Spells::RaidEffectGroup(spell), uint32(0));
    }
}

TEST(RaidEffectGroup_TheRaidsDamageBuffsCountOnce)
{
    // Communion's (the Retribution Aura overflow), Ferocious Inspiration and Arcane Tactics
    CHECK(Spells::RaidEffectGroup(75447) != 0);
    CHECK_EQ(Spells::RaidEffectGroup(82930), Spells::RaidEffectGroup(75447));
    CHECK_EQ(Spells::RaidEffectGroup(63531), Spells::RaidEffectGroup(75447));
    CHECK(Spells::RaidEffectGroup(75447) != Spells::RaidEffectGroup(1490));
}

TEST(RaidEffectGroup_PhysicalVulnerabilityCountsOnce)
{
    for (uint32 spell : { 81325u, 81326u, 30069u, 30070u, 50518u, 55749u, 58683u, 58684u })
    {
        CHECK(Spells::TakenPercentCountsOnce(spell));
    }
}
