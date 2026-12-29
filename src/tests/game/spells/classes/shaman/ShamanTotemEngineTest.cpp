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

/// Tests of the engine change the shaman round makes outside any class script: how many positions a summon lays out
/// (Spells::SummonPositionCount, which Spell::EffectSummonType reads) and whether a totem casts its second spell
/// (Totem::CastsSecondSpell, which Totem::Summon and Totem::UnSummon read). Scenarios 1600 to 1604 record the totems in
/// play.

#include "support/TestHarness.h"
#include "spells/pipeline/SummonRules.h"
#include "entities/creature/Totem.h"
#include "data/dbc/DBCEnums.h"

#include <cstdint>

TEST(ShamanTotemEngine_ATotemSummonIsOnePositionWhateverItsValueIs)
{
    // The values of the effects of Fire Elemental Totem (2894), Earth Elemental Totem (2062) and Stoneclaw Totem (5730) in the
    // client's data: the totems' health, which the position list used to take for a count.
    for (int32 health : { 3888, 7400, 50, 5, 1 })
    {
        CHECK_EQ(Spells::SummonPositionCount(health, UNITNAME_SUMMON_TITLE_TOTEM, 63), uint32(1));
        // Properties 121 (the battlestands' totems) and 647 (Anti-Magic Zone), which have no title, are totems too.
        CHECK_EQ(Spells::SummonPositionCount(health, UNITNAME_SUMMON_TITLE_NONE, 121), uint32(1));
        CHECK_EQ(Spells::SummonPositionCount(health, UNITNAME_SUMMON_TITLE_NONE, 647), uint32(1));
    }
}

TEST(ShamanTotemEngine_AnyOtherSummonKeepsItsValueAsItsCount)
{
    // Properties 61 mix guardians, totems and statues: the engine tells a totem from a guardian by the creature, after
    // the list is laid out, so its value stays the count.
    CHECK_EQ(Spells::SummonPositionCount(7400, UNITNAME_SUMMON_TITLE_GUARDIAN, 61), uint32(7400));
    CHECK_EQ(Spells::SummonPositionCount(3, UNITNAME_SUMMON_TITLE_GUARDIAN, 61), uint32(3));
    // The other titles: a guardian, a minion, a companion and the summon with no title and no totem properties.
    for (uint32 title : { uint32(UNITNAME_SUMMON_TITLE_NONE), uint32(UNITNAME_SUMMON_TITLE_PET),
                          uint32(UNITNAME_SUMMON_TITLE_GUARDIAN), uint32(UNITNAME_SUMMON_TITLE_MINION),
                          uint32(UNITNAME_SUMMON_TITLE_COMPANION), uint32(UNITNAME_SUMMON_TITLE_VEHICLE) })
    {
        CHECK_EQ(Spells::SummonPositionCount(4, title, 1021), uint32(4));
        CHECK_EQ(Spells::SummonPositionCount(1, title, 1021), uint32(1));
    }
    // A value of nothing or less is still one summon.
    CHECK_EQ(Spells::SummonPositionCount(0, UNITNAME_SUMMON_TITLE_GUARDIAN, 1021), uint32(1));
    CHECK_EQ(Spells::SummonPositionCount(-7, UNITNAME_SUMMON_TITLE_NONE, 1021), uint32(1));
    CHECK_EQ(Spells::SummonPositionCount(INT32_MAX, UNITNAME_SUMMON_TITLE_GUARDIAN, 1021), uint32(INT32_MAX));
}

TEST(ShamanTotemEngine_TheTotemTitleIsTheClientsAndThePropertiesAreTheTotemsOnes)
{
    CHECK_EQ(Spells::kTotemSummonTitle, uint32(UNITNAME_SUMMON_TITLE_TOTEM));
    CHECK_EQ(Spells::kTotemSummonPropertiesBattlestand, uint32(121));
    CHECK_EQ(Spells::kTotemSummonPropertiesAntiMagicZone, uint32(647));
}

TEST(ShamanTotemEngine_ATotemCastsItsSecondSpellOnlyForAPlayerOwnerAndOnlyWhenItHasOne)
{
    // Healing Stream Totem's second spell (8185), a player owns it: it casts it.
    CHECK(Totem::CastsSecondSpell(8185, true));
    // The same template under a creature: the six NPC totems that carry a second spell keep it as data.
    CHECK(!Totem::CastsSecondSpell(8185, false));
    // A template with no second spell casts none, whoever owns it.
    CHECK(!Totem::CastsSecondSpell(0, true));
    CHECK(!Totem::CastsSecondSpell(0, false));
}

TEST(ShamanTotemEngine_CallOfTheElementsPaysATotemOnlyWhenTheCasterHoldsItsCost)
{
    // The four bar totems of the base mana of a level 85 shaman (the retail capture: 1991, 596, 2190 and so on): paid for
    // when the mana holds the cost, at the cost exactly too.
    CHECK(Totem::CallOfTheElementsCharge(20000, 1991));
    CHECK(Totem::CallOfTheElementsCharge(1991, 1991));
    // A totem the mana does not reach is skipped.
    CHECK(!Totem::CallOfTheElementsCharge(1990, 1991));
    CHECK(!Totem::CallOfTheElementsCharge(0, 596));
    // A totem that costs nothing is paid for with no mana at all.
    CHECK(Totem::CallOfTheElementsCharge(0, 0));
}

TEST(SummonPositions_AValueThatIsNoCountSummonsOne)
{
    // a value that grows with the level or the scaling row (Summon Infernal's 85, Power Word: Barrier's 21225)
    CHECK_EQ(Spells::SummonPositionCount(85, UNITNAME_SUMMON_TITLE_MINION, 711, true), uint32(1));
    CHECK_EQ(Spells::SummonPositionCount(21225, UNITNAME_SUMMON_TITLE_NONE, 3149, true), uint32(1));
    // the properties whose value is a health or a spell id
    for (uint32 properties : { 1381u, 3003u, 3140u, 3141u })
    {
        CHECK_EQ(Spells::SummonPositionCount(10000, UNITNAME_SUMMON_TITLE_NONE, properties), uint32(1));
    }
    // a real count stays (VanCleef's Allies)
    CHECK_EQ(Spells::SummonPositionCount(2, UNITNAME_SUMMON_TITLE_GUARDIAN, 1021, false), uint32(2));
}

