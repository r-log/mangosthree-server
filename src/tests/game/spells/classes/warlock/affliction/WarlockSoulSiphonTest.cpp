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

/// Tests of the leaves of the warlock's soul siphon (affliction/SoulSiphon.cpp).

#include "support/TestHarness.h"
#include "spells/classes/warlock/affliction/SoulSiphon.h"
#include "game/spells/classes/warlock/WarlockTestHelpers.h"

#include <cstddef>

using namespace WarlockTests;

TEST(WarlockDrainTalents_SoulSiphonsEffectsAreTheRuledListInOrder)
{
    // Corruption, Bane of Agony, Bane of Doom, Seed of Corruption, Unstable Affliction, Haunt, Shadow Embrace (the
    // debuffs of its three ranks), the four curses, Fear, Howl of Terror, Death Coil and the Nightmare (its two ranks).
    uint32 const wanted[][3] =
    {
        { 172, 0, 0 }, { 980, 0, 0 }, { 603, 0, 0 }, { 27243, 0, 0 }, { 30108, 0, 0 }, { 48181, 0, 0 },
        { 32386, 32388, 32389 }, { 1490, 0, 0 }, { 702, 0, 0 }, { 1714, 0, 0 }, { 18223, 0, 0 }, { 5782, 0, 0 },
        { 5484, 0, 0 }, { 6789, 0, 0 }, { 60946, 60947, 0 }
    };
    CHECK_EQ(Warlock::SoulSiphonEffectCount(), sizeof(wanted) / sizeof(wanted[0]));
    for (std::size_t effect = 0; effect < sizeof(wanted) / sizeof(wanted[0]); ++effect)
    {
        for (std::size_t alternative = 0; alternative < 3; ++alternative)
        {
            CHECK_EQ(Warlock::SoulSiphonEffectSpell(effect, alternative), wanted[effect][alternative]);
        }
    }

    // Beyond the list and the three alternatives: 0.
    CHECK_EQ(Warlock::SoulSiphonEffectSpell(sizeof(wanted) / sizeof(wanted[0]), 0), uint32(0));
    CHECK_EQ(Warlock::SoulSiphonEffectSpell(0, 3), uint32(0));
    CHECK_EQ(Warlock::SoulSiphonEffectSpell(0xFFFFFFFFu, 0), uint32(0));

    // The drains, Shadowflame's damage over time and Jinx's two curses are not in it.
    for (std::size_t effect = 0; effect < Warlock::SoulSiphonEffectCount(); ++effect)
    {
        for (std::size_t alternative = 0; alternative < 3; ++alternative)
        {
            uint32 const spellId = Warlock::SoulSiphonEffectSpell(effect, alternative);
            CHECK(spellId != DRAIN_LIFE && spellId != DRAIN_LIFE_SOULBURN && spellId != DRAIN_SOUL);
            CHECK(spellId != SHADOWFLAME_DOT && spellId != JINX_1 && spellId != JINX_2);
        }
    }
}

TEST(WarlockDrainTalents_SoulSiphonCountsTheWarlocksOwnEffectsOnceEach)
{
    StoreHeldForDrainTalents();

    BareCreature warlock, other, victim, clean;
    warlock.Be(50249, 710001);
    other.Be(50249, 710002);
    Holders holders;
    CHECK_EQ(Warlock::SoulSiphonCount(clean, warlock.GetObjectGuid()), uint32(0));
    CHECK_EQ(Warlock::SoulSiphonCount(victim, warlock.GetObjectGuid()), uint32(0));

    // His Corruption and Unstable Affliction: two.
    holders.Hold(CORRUPTION, victim, warlock);
    holders.Hold(UNSTABLE_AFFLICTION, victim, warlock);
    CHECK_EQ(Warlock::SoulSiphonCount(victim, warlock.GetObjectGuid()), uint32(2));

    // Another warlock's Bane of Agony, and his own drains, Shadowflame's damage over time and Jinx's curses, are not
    // his effects.
    holders.Hold(BANE_OF_AGONY, victim, other);
    holders.Hold(DRAIN_LIFE, victim, warlock);
    holders.Hold(DRAIN_LIFE_SOULBURN, victim, warlock);
    holders.Hold(DRAIN_SOUL, victim, warlock);
    holders.Hold(SHADOWFLAME_DOT, victim, warlock);
    holders.Hold(JINX_1, victim, warlock);
    holders.Hold(JINX_2, victim, warlock);
    CHECK_EQ(Warlock::SoulSiphonCount(victim, warlock.GetObjectGuid()), uint32(2));
    CHECK_EQ(Warlock::SoulSiphonCount(victim, other.GetObjectGuid()), uint32(1));

    // Shadow Embrace and the Nightmare count once, whichever of their ranks' debuffs the victim holds, and all of them
    // together once.
    holders.Hold(SHADOW_EMBRACE_1, victim, warlock);
    CHECK_EQ(Warlock::SoulSiphonCount(victim, warlock.GetObjectGuid()), uint32(3));
    holders.Hold(SHADOW_EMBRACE_2, victim, warlock);
    holders.Hold(SHADOW_EMBRACE_3, victim, warlock);
    CHECK_EQ(Warlock::SoulSiphonCount(victim, warlock.GetObjectGuid()), uint32(3));
    holders.Hold(NIGHTMARE_2, victim, warlock);
    CHECK_EQ(Warlock::SoulSiphonCount(victim, warlock.GetObjectGuid()), uint32(4));
    holders.Hold(NIGHTMARE_1, victim, warlock);
    CHECK_EQ(Warlock::SoulSiphonCount(victim, warlock.GetObjectGuid()), uint32(4));

    // A curse, Fear, Howl of Terror, Death Coil, Haunt, Seed and Bane of Doom: each one more.
    uint32 expected = 4;
    for (uint32 spellId : { 1490u, 702u, 1714u, 18223u, FEAR, 5484u, 6789u, HAUNT, SEED_OF_CORRUPTION, BANE_OF_DOOM })
    {
        holders.Hold(spellId, victim, warlock);
        CHECK_EQ(Warlock::SoulSiphonCount(victim, warlock.GetObjectGuid()), ++expected);
    }
    CHECK_EQ(expected, uint32(14));

    // Bane of Agony of his own: the fifteenth, the whole list.
    holders.Hold(BANE_OF_AGONY, victim, warlock);
    CHECK_EQ(Warlock::SoulSiphonCount(victim, warlock.GetObjectGuid()), uint32(15));
    ForgetStored();
}

TEST(WarlockDrainTalents_SoulSiphonsNumbersAreTheClientsDataAndTheCapHolds)
{
    StoreTalents();

    // 17804 and 17805: the first effect 3 and 6 percent for each effect, the second 9 and 18 at most.
    CHECK_EQ(Warlock::SoulSiphonStep(1), int32(3));
    CHECK_EQ(Warlock::SoulSiphonStep(2), int32(6));
    CHECK_EQ(Warlock::SoulSiphonCap(1), int32(9));
    CHECK_EQ(Warlock::SoulSiphonCap(2), int32(18));
    for (uint32 rank : { 0u, 3u, 0xFFFFFFFFu })
    {
        CHECK_EQ(Warlock::SoulSiphonStep(rank), int32(0));
        CHECK_EQ(Warlock::SoulSiphonCap(rank), int32(0));
    }

    // Zero to four effects at each rank: 0, 3, 6, 9, 9 and 0, 6, 12, 18, 18.
    int32 const first[] = { 0, 3, 6, 9, 9 };
    int32 const second[] = { 0, 6, 12, 18, 18 };
    for (uint32 count = 0; count < 5; ++count)
    {
        CHECK_EQ(Warlock::SoulSiphonPercent(count, Warlock::SoulSiphonStep(1), Warlock::SoulSiphonCap(1)), first[count]);
        CHECK_EQ(Warlock::SoulSiphonPercent(count, Warlock::SoulSiphonStep(2), Warlock::SoulSiphonCap(2)), second[count]);
    }

    // The whole list, and a count well above it, stay at the cap; a step or a cap of 0 gives none.
    CHECK_EQ(Warlock::SoulSiphonPercent(15, 6, 18), int32(18));
    CHECK_EQ(Warlock::SoulSiphonPercent(0xFFFFFFFFu, 0x7FFFFFFF, 18), int32(18));
    CHECK_EQ(Warlock::SoulSiphonPercent(3, 0, 18), int32(0));
    CHECK_EQ(Warlock::SoulSiphonPercent(3, 6, 0), int32(0));
    CHECK_EQ(Warlock::SoulSiphonPercent(3, -6, 18), int32(0));
    ForgetStored();
}

TEST(WarlockDrainTalents_SoulSiphonsRankIsTheHighestPassiveAuraTheWarlockHolds)
{
    StoreTalents();

    BareCreature none, first, second, both;
    Holders holders;
    holders.Hold(SOUL_SIPHON_1, first, first);
    holders.Hold(SOUL_SIPHON_2, second, second);
    holders.Hold(SOUL_SIPHON_1, both, both);
    holders.Hold(SOUL_SIPHON_2, both, both);
    CHECK_EQ(Warlock::SoulSiphonRank(none), uint32(0));
    CHECK_EQ(Warlock::SoulSiphonRank(first), uint32(1));
    CHECK_EQ(Warlock::SoulSiphonRank(second), uint32(2));
    CHECK_EQ(Warlock::SoulSiphonRank(both), uint32(2));
    ForgetStored();
}

TEST(WarlockDrainTalents_ASoulSiphonRowRaisesADrainByTheWarlocksOwnEffectsUpToTheCap)
{
    StoreTalents();
    StoreHeldForDrainTalents();

    BareCreature warlock, first, plain, other, victim;
    warlock.Be(50249, 710011);
    first.Be(50249, 710012);
    plain.Be(50249, 710013);
    other.Be(50249, 710014);
    Holders holders;
    holders.Hold(SOUL_SIPHON_2, warlock, warlock);
    holders.Hold(SOUL_SIPHON_1, first, first);

    // A clean victim: 1.00 on each of the three drains.
    for (uint32 drain : { DRAIN_LIFE, DRAIN_LIFE_SOULBURN, DRAIN_SOUL })
    {
        CHECK(Near(DoneFor(drain, drain, warlock, victim), 1.0f));
    }

    // His Corruption and Unstable Affliction: 1.12 (rank 2: 6% each), on each of the three.
    holders.Hold(CORRUPTION, victim, warlock);
    holders.Hold(UNSTABLE_AFFLICTION, victim, warlock);
    for (uint32 drain : { DRAIN_LIFE, DRAIN_LIFE_SOULBURN, DRAIN_SOUL })
    {
        CHECK(Near(DoneFor(drain, drain, warlock, victim), 1.12f));
    }

    // Another warlock's Corruption beside his own, and his own drain, change nothing; a third effect of his is the cap.
    holders.Hold(CORRUPTION, victim, other);
    holders.Hold(DRAIN_LIFE, victim, warlock);
    CHECK(Near(DoneFor(DRAIN_LIFE, DRAIN_LIFE, warlock, victim), 1.12f));
    holders.Hold(BANE_OF_AGONY, victim, warlock);
    CHECK(Near(DoneFor(DRAIN_LIFE, DRAIN_LIFE, warlock, victim), 1.18f));
    holders.Hold(HAUNT, victim, warlock);
    holders.Hold(FEAR, victim, warlock);
    CHECK(Near(DoneFor(DRAIN_LIFE, DRAIN_LIFE, warlock, victim), 1.18f));

    // Rank 1 gets 3% each up to 9%; no talent gets nothing.
    CHECK(Near(DoneFor(DRAIN_LIFE, DRAIN_LIFE, first, victim), 1.0f));
    holders.Hold(CORRUPTION, victim, first);
    CHECK(Near(DoneFor(DRAIN_LIFE, DRAIN_LIFE, first, victim), 1.03f));
    CHECK(Near(DoneFor(DRAIN_LIFE, DRAIN_LIFE, plain, victim), 1.0f));
    ForgetStored();
}
