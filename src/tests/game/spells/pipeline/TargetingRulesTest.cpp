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

/// The targeting rule of spells/pipeline/TargetingRules.h (Camouflage, Smoke Bomb) over plain values.

#include "support/TestHarness.h"

#include "data/dbc/DBCStructure.h"

#include "spells/pipeline/TargetingRules.h"

TEST(TargetingRules_AHostileCasterOutOfReachIsRefused)
{
    CHECK(Spells::TargetingInterfered(true, true, false, false));
}

TEST(TargetingRules_WithoutTheAuraInReachAFriendOrTheSameCloudAimsFreely)
{
    CHECK(!Spells::TargetingInterfered(false, true, false, false));
    CHECK(!Spells::TargetingInterfered(true, false, false, false));
    CHECK(!Spells::TargetingInterfered(true, true, true, false));
    CHECK(!Spells::TargetingInterfered(true, true, false, true));
}

TEST(TargetingRules_AHostileCloudKeepsACasterFromAimingOut)
{
    CHECK(Spells::AimingOutInterfered(true, false, false));
    CHECK(!Spells::AimingOutInterfered(true, false, true));
    CHECK(!Spells::AimingOutInterfered(true, true, false));
    CHECK(!Spells::AimingOutInterfered(true, true, true));
    CHECK(!Spells::AimingOutInterfered(false, false, false));
    CHECK(!Spells::AimingOutInterfered(false, false, true));
    CHECK(!Spells::AimingOutInterfered(false, true, false));
    CHECK(!Spells::AimingOutInterfered(false, true, true));
}

TEST(TargetingRules_APartyMemberTargetIsOfTheCastersGroup)
{
    CHECK(Spells::TargetsOwnGroup(35));
    CHECK(Spells::TargetsOwnGroup(57));
    CHECK(Spells::TargetsOwnGroup(61));
    CHECK(!Spells::TargetsOwnGroup(6));
    CHECK(!Spells::TargetsOwnGroup(21));
}

TEST(TargetingRules_TheSmokeCloudsPulseAndHealingRainsHealKeepTheirPoint)
{
    CHECK(Spells::KeepsGivenPoint(88611));
    CHECK(Spells::KeepsGivenPoint(73921));                  // Healing Rain's heal sees from the rain
    CHECK(!Spells::KeepsGivenPoint(73920));
    CHECK(!Spells::KeepsGivenPoint(76577));
    CHECK(!Spells::KeepsGivenPoint(81269));
}

TEST(TargetingRules_AnImpactKeepsThePointItsMissileFlewTo)
{
    CHECK(!Spells::AreaFallsOnCaster(true, true, false, 65045));    // given a bare point
    CHECK(Spells::AreaFallsOnCaster(true, true, true, 65045));      // aimed at a unit
    CHECK(Spells::AreaFallsOnCaster(false, true, false, 65045));    // no point at all
    CHECK(Spells::AreaFallsOnCaster(false, false, true, 65045));
    CHECK(!Spells::AreaFallsOnCaster(true, false, true, 65045));    // a player's own cast at a point
    CHECK(!Spells::AreaFallsOnCaster(true, true, true, 88611));
}

TEST(TargetingRules_ATriggerWhoseOnlyTargetIsTheDestinationCastsThere)
{
    SpellEffectEntry effect;
    effect.ImplicitTarget_0 = 87;
    effect.ImplicitTarget_1 = 0;
    CHECK(Spells::TriggersAtDestination(effect));           // Summon Infernal's second effect, Hurl Boulder's third
    effect.ImplicitTarget_1 = 31;
    CHECK(!Spells::TriggersAtDestination(effect));          // the units around it
    effect.ImplicitTarget_0 = 1;
    effect.ImplicitTarget_1 = 0;
    CHECK(!Spells::TriggersAtDestination(effect));
}

TEST(TargetingRules_AForceCastsSpellThatAimsAtAUnitAimsAtTheCaster)
{
    SpellEffectEntry effect;
    effect.ImplicitTarget_0 = 25;
    effect.ImplicitTarget_1 = 0;
    CHECK(Spells::AimsAtAnotherUnit(effect));               // Ride Vehicle, the Wyrmrest Defender mount
    effect.ImplicitTarget_0 = 1;
    effect.ImplicitTarget_1 = 25;
    CHECK(Spells::AimsAtAnotherUnit(effect));
    effect.ImplicitTarget_1 = 0;
    CHECK(!Spells::AimsAtAnotherUnit(effect));              // the unit casts it at itself
    effect.ImplicitTarget_0 = 21;                           // Leap of Faith's aura
    CHECK(!Spells::AimsAtAnotherUnit(effect));
}

TEST(TargetingRules_OnlyASpeedlessCastWouldBorrowItsTriggersMissileSpeed)
{
    // two bare Spell.dbc rows, neither in the store
    alignas(SpellEntry) static unsigned char rows[2][sizeof(SpellEntry)] = {};
    SpellEntry& missile = *reinterpret_cast<SpellEntry*>(rows[0]);
    SpellEntry& instant = *reinterpret_cast<SpellEntry*>(rows[1]);
    missile.Speed = 24.0f;
    CHECK(Spells::BorrowsMissileSpeed(missile, instant));
    CHECK(!Spells::BorrowsMissileSpeed(instant, instant));
    CHECK(!Spells::BorrowsMissileSpeed(missile, missile));
    CHECK(!Spells::BorrowsMissileSpeed(instant, missile));
}

TEST(TargetingRules_ARaidBossAttemptTakesOneCombatResurrectionOfTenAndThreeOfTwentyFive)
{
    CHECK_EQ(Spells::BattleResurrectionLimit(10), uint32(1));
    CHECK_EQ(Spells::BattleResurrectionLimit(25), uint32(3));
    CHECK_EQ(Spells::BattleResurrectionLimit(40), uint32(0));
    CHECK_EQ(Spells::BattleResurrectionLimit(5), uint32(0));
}

TEST(TargetingRules_ACastAnAuraTriggeredWithNoProcsSpendsItsModifiersAloneAtItsEnd)
{
    CHECK(Spells::ProcsAtCastEnd(42, false));
    CHECK(!Spells::ProcsAtCastEnd(42, true));
    CHECK(!Spells::ProcsAtCastEnd(4, true));
    CHECK(Spells::ProcsAtCastEnd(107, true));
    CHECK(Spells::ProcsAtCastEnd(108, true));
}

TEST(TargetingRules_ATriggeredAreaOnAPlacedPointIsSeenFromThatPoint)
{
    // the effects' targets as Spell.dbc holds them: Blizzard's pulse (76, 16), Solar Beam's (87, 16), Healing Rain's
    // heal (87, 31), Arcane Explosion (22, 15) and a cast aimed by a player at the ground (16, 0)
    auto const effectOf = [](uint32 targetA, uint32 targetB)
    {
        SpellEffectEntry effect;
        effect.ImplicitTarget_0 = targetA;
        effect.ImplicitTarget_1 = targetB;
        return effect;
    };
    CHECK(Spells::SeesFromPlacedPoint(true, false, effectOf(76, 16)));
    CHECK(Spells::SeesFromPlacedPoint(true, false, effectOf(87, 16)));
    CHECK(Spells::SeesFromPlacedPoint(true, false, effectOf(87, 31)));
    CHECK(Spells::SeesFromPlacedPoint(true, false, effectOf(87, 8)));       // the flames of Hurl Boulder (65045)
    CHECK(!Spells::SeesFromPlacedPoint(false, false, effectOf(87, 16)));
    CHECK(!Spells::SeesFromPlacedPoint(true, false, effectOf(22, 15)));
    CHECK(!Spells::SeesFromPlacedPoint(true, false, effectOf(16, 0)));
    // Atonement's heal is aimed at the unit it heals: sight stays with the priest
    CHECK(!Spells::SeesFromPlacedPoint(true, true, effectOf(87, 31)));
    CHECK(Spells::SeesFromAimedUnit(82327));
}
