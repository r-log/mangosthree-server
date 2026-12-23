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

/// Tests of the leaves of the warlock's aftermath (destruction/Aftermath.cpp).

#include "support/TestHarness.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/classes/warlock/destruction/Aftermath.h"
#include "spells/classes/warlock/destruction/ImprovedSoulFire.h"
#include "spells/classes/warlock/destruction/SoulLeech.h"
#include "spells/data/SpellMgr.h"
#include "game/spells/classes/warlock/WarlockTestHelpers.h"

#include <cstddef>

using namespace WarlockTests;

namespace
{
    uint32 const AFTERMATH_RANK_1 = 85113;

    uint32 const AFTERMATH_RANK_2 = 85114;

    uint32 const CONFLAGRATE = 17962;

    uint32 const RAIN_OF_FIRE = 5740;
}

TEST(WarlockDestructionProcs_TheThreeFilesHoldTheirSixRowsInTheGame)
{
    // Aftermath, Improved Soul Fire and Soul Leech: an on-proc row for each rank, two a file. No default.
    SpellHandlerRegistry registry;
    CHECK_EQ(Warlock::RegisterAftermath(registry), uint32(2));
    CHECK_EQ(Warlock::RegisterImprovedSoulFire(registry), uint32(2));
    CHECK_EQ(Warlock::RegisterSoulLeech(registry), uint32(2));
    CHECK_EQ(registry.Count(), std::size_t(6));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(OnProcHook::Key), std::size_t(6));

    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    for (uint32 spellId : { AFTERMATH_RANK_1, AFTERMATH_RANK_2, IMPROVED_SOUL_FIRE_RANK_1, IMPROVED_SOUL_FIRE_RANK_2,
                            SOUL_LEECH_RANK_1, SOUL_LEECH_RANK_2 })
    {
        CHECK(registry.Find<OnProcHook>(spellId) != NULL);
        CHECK(game.Find<OnProcHook>(spellId) == registry.Find<OnProcHook>(spellId));
    }

    // A talent's two ranks share their body; the three talents have a body each.
    CHECK(registry.Find<OnProcHook>(AFTERMATH_RANK_1) == registry.Find<OnProcHook>(AFTERMATH_RANK_2));
    CHECK(registry.Find<OnProcHook>(IMPROVED_SOUL_FIRE_RANK_1) == registry.Find<OnProcHook>(IMPROVED_SOUL_FIRE_RANK_2));
    CHECK(registry.Find<OnProcHook>(SOUL_LEECH_RANK_1) == registry.Find<OnProcHook>(SOUL_LEECH_RANK_2));

    // What the rows cast, the other spell of the pairs the data holds and the spells a row's mask names hold none: the
    // daze (18118), the stun (85387), the buff (85383), the test realm's twin (85385), the heal (30294) and the grant
    // (57669), the third rank of Soul Leech that the data lacks (30296), Rain of Fire's channel and Shadow and Flame.
    for (uint32 spellId : { uint32(18118), uint32(85387), uint32(85383), uint32(85385), uint32(30294), uint32(57669),
                            uint32(30296), RAIN_OF_FIRE, uint32(17793), uint32(17801) })
    {
        CHECK(registry.Find<OnProcHook>(spellId) == NULL);
    }
}

TEST(WarlockDestructionProcs_AnAftermathEventIsAHitOfConflagrateOrATickOfRainOfFire)
{
    CHECK(Warlock::AftermathEvent(CONFLAGRATE) == Warlock::AFTERMATH_DAZE);
    CHECK(Warlock::AftermathEvent(RAIN_OF_FIRE_TICK) == Warlock::AFTERMATH_STUN);

    // The channel of Rain of Fire (its mask is the tick's), Hellfire's tick, Immolate, Shadow Bolt, no spell and Aftermath's
    // own two ranks are no event.
    for (uint32 spellId : { RAIN_OF_FIRE, HELLFIRE_TICK, IMMOLATE, SHADOW_BOLT, uint32(0), AFTERMATH_RANK_1,
                            AFTERMATH_RANK_2, uint32(18118), uint32(85387) })
    {
        CHECK(Warlock::AftermathEvent(spellId) == Warlock::AFTERMATH_NONE);
    }
}

TEST(WarlockDestructionProcs_TheStunIsRolledAtTheSecondEffectsValueAndNeverAboveACertainty)
{
    // 85113's second effect holds 6, 85114's 12.
    CHECK_EQ(Warlock::AftermathStunChance(6), int32(6));
    CHECK_EQ(Warlock::AftermathStunChance(12), int32(12));

    // A value of 0 or less is no chance; one above a hundred is a certainty.
    CHECK_EQ(Warlock::AftermathStunChance(0), int32(0));
    CHECK_EQ(Warlock::AftermathStunChance(-5), int32(0));
    CHECK_EQ(Warlock::AftermathStunChance(100), int32(100));
    CHECK_EQ(Warlock::AftermathStunChance(250), int32(100));
}

TEST(WarlockDestructionProcs_ARollIsAWonDrawBelowTheChance)
{
    // The daze at 50 percent (rank 1): a draw of 0 to 49 wins, 50 to 99 does not.
    CHECK(Warlock::AftermathRolls(50, 0));
    CHECK(Warlock::AftermathRolls(50, 49));
    CHECK(!Warlock::AftermathRolls(50, 50));
    CHECK(!Warlock::AftermathRolls(50, 99));

    // At 100 percent (rank 2) every draw wins, whatever the draw.
    CHECK(Warlock::AftermathRolls(100, 0));
    CHECK(Warlock::AftermathRolls(100, 99));
    CHECK(Warlock::AftermathRolls(120, 99));

    // The stun at 6 and 12 percent.
    CHECK(Warlock::AftermathRolls(6, 5));
    CHECK(!Warlock::AftermathRolls(6, 6));
    CHECK(Warlock::AftermathRolls(12, 11));
    CHECK(!Warlock::AftermathRolls(12, 12));

    // A chance of 0 or less never wins.
    CHECK(!Warlock::AftermathRolls(0, 0));
    CHECK(!Warlock::AftermathRolls(-1, 0));
}

TEST(WarlockDestructionProcs_AnEffectButTheFirstReachesNoRow)
{
    // A proc-trigger aura or a dummy aura reaches a row once for each of its effects: only the first answers. Aftermath's
    // second effect (the stun's value) has no aura, so the engine never reaches it; Improved Soul Fire's two and
    // Soul Leech's other effects are the same.
    BareCreatureLeavingAuras owner;
    for (SpellEffectIndex index : { EFFECT_INDEX_1, EFFECT_INDEX_2 })
    {
        for (uint32 spellId : { AFTERMATH_RANK_1, AFTERMATH_RANK_2 })
        {
            CHECK(OnProc(spellId, owner, &owner, index, CONFLAGRATE, 6) == SPELL_AURA_PROC_CANT_TRIGGER);
            CHECK(OnProc(spellId, owner, &owner, index, RAIN_OF_FIRE_TICK, 6) == SPELL_AURA_PROC_CANT_TRIGGER);
        }
        for (uint32 spellId : { IMPROVED_SOUL_FIRE_RANK_1, IMPROVED_SOUL_FIRE_RANK_2 })
        {
            CHECK(OnProc(spellId, owner, &owner, index, 6353, 8) == SPELL_AURA_PROC_CANT_TRIGGER);
        }
        for (uint32 spellId : { SOUL_LEECH_RANK_1, SOUL_LEECH_RANK_2 })
        {
            CHECK(OnProc(spellId, owner, &owner, index, 17877, 4) == SPELL_AURA_PROC_CANT_TRIGGER);
        }
    }
}

TEST(WarlockDestructionProcs_AftermathCastsNothingForAnEventThatIsNoneOfItsOwn)
{
    BareCreatureLeavingAuras owner;
    BareCreatureLeavingAuras victim;

    // A spell that is no event (Shadow Bolt, Immolate, the channel, Hellfire's tick) and an event with no spell (a swing):
    // refused at the first effect, whatever the unit the hit struck.
    for (uint32 spellId : { AFTERMATH_RANK_1, AFTERMATH_RANK_2 })
    {
        for (uint32 procSpellId : { SHADOW_BOLT, IMMOLATE, RAIN_OF_FIRE, HELLFIRE_TICK, uint32(0) })
        {
            CHECK(OnProc(spellId, owner, &victim, EFFECT_INDEX_0, procSpellId, 6) == SPELL_AURA_PROC_CANT_TRIGGER);
        }

        // Conflagrate's hit and Rain of Fire's tick with no unit they hit: nothing to daze or stun.
        CHECK(OnProc(spellId, owner, NULL, EFFECT_INDEX_0, CONFLAGRATE, 6) == SPELL_AURA_PROC_CANT_TRIGGER);
        CHECK(OnProc(spellId, owner, NULL, EFFECT_INDEX_0, RAIN_OF_FIRE_TICK, 6) == SPELL_AURA_PROC_CANT_TRIGGER);
    }
}
