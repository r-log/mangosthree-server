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


/// Tests of the totem placement's scoping: which summon effects the 3-yard radius of targets 41-44 reaches
/// (Spells::SummonMakesTotem, which Spell::SetTargetMap reads). Scenario 1753 records the placement itself.

#include "support/TestHarness.h"
#include "spells/pipeline/SummonRules.h"
#include "data/dbc/DBCEnums.h"
#include "data/dbc/SharedDefines.h"

#include <cstdint>

TEST(ShamanTotemPlacement_ASummonOfTheTotemTitleIsATotem)
{
    // Searing Totem's, Stoneskin Totem's and Windfury Totem's properties (63, 81, 83): wild or friendly, titled totem.
    for (uint32 id : { uint32(63), uint32(81), uint32(83) })
    {
        CHECK(Spells::SummonMakesTotem(SUMMON_PROP_GROUP_FRIENDLY, UNITNAME_SUMMON_TITLE_TOTEM, id, 0, 0));
        CHECK(Spells::SummonMakesTotem(SUMMON_PROP_GROUP_WILD, UNITNAME_SUMMON_TITLE_TOTEM, id, 0, 0));
    }
}

TEST(ShamanTotemPlacement_TheBattlestandsAndAntiMagicZoneAreTotems)
{
    CHECK(Spells::SummonMakesTotem(SUMMON_PROP_GROUP_WILD, UNITNAME_SUMMON_TITLE_NONE, 121, 0, 0));
    CHECK(Spells::SummonMakesTotem(SUMMON_PROP_GROUP_FRIENDLY, UNITNAME_SUMMON_TITLE_NONE, 647, 0, 0));
    CHECK(!Spells::SummonMakesTotem(SUMMON_PROP_GROUP_WILD, UNITNAME_SUMMON_TITLE_NONE, 1021, 0, 0));
}

TEST(ShamanTotemPlacement_TheMixedPropertiesAreTotemsByIconOrCreatureType)
{
    CHECK(Spells::SummonMakesTotem(SUMMON_PROP_GROUP_WILD, UNITNAME_SUMMON_TITLE_GUARDIAN, 61, 2056, 0));
    CHECK(Spells::SummonMakesTotem(SUMMON_PROP_GROUP_WILD, UNITNAME_SUMMON_TITLE_GUARDIAN, 61, 0, CREATURE_TYPE_TOTEM));
    CHECK(!Spells::SummonMakesTotem(SUMMON_PROP_GROUP_WILD, UNITNAME_SUMMON_TITLE_GUARDIAN, 61, 0, 0));
    // A guardian of any other properties is a guardian whatever its creature.
    CHECK(!Spells::SummonMakesTotem(SUMMON_PROP_GROUP_WILD, UNITNAME_SUMMON_TITLE_GUARDIAN, 1, 2056, CREATURE_TYPE_TOTEM));
}

TEST(ShamanTotemPlacement_OtherSummonsAreNotTotems)
{
    // A pet, a vehicle and a controllable group are never routed to the totem summon, whatever their title.
    for (uint32 control : { uint32(SUMMON_PROP_GROUP_PETS), uint32(SUMMON_PROP_GROUP_CONTROLLABLE), uint32(SUMMON_PROP_GROUP_VEHICLE) })
    {
        CHECK(!Spells::SummonMakesTotem(control, UNITNAME_SUMMON_TITLE_TOTEM, 63, 0, CREATURE_TYPE_TOTEM));
    }
    for (uint32 title : { uint32(UNITNAME_SUMMON_TITLE_PET), uint32(UNITNAME_SUMMON_TITLE_MINION), uint32(UNITNAME_SUMMON_TITLE_COMPANION),
                          uint32(UNITNAME_SUMMON_TITLE_CONSTRUCT), uint32(UNITNAME_SUMMON_TITLE_VEHICLE) })
    {
        CHECK(!Spells::SummonMakesTotem(SUMMON_PROP_GROUP_WILD, title, 1021, 2056, CREATURE_TYPE_TOTEM));
    }
}

TEST(ShamanTotemPlacement_TheDistanceIsTheSniffedThreeYards)
{
    CHECK(Spells::kTotemPlacementDistance == 3.0f);
}

TEST(ShamanTotemPlacement_APointOutOfSightOrOffALedgeIsNotUsed)
{
    // The point stands when he sees it and its ground is within 5 yards of his; otherwise the totem stands on his spot.
    CHECK(Spells::TotemPointUsable(true, 100.0f, 100.0f));
    CHECK(Spells::TotemPointUsable(true, 104.5f, 100.0f));
    CHECK(Spells::TotemPointUsable(true, 95.5f, 100.0f));
    CHECK(!Spells::TotemPointUsable(false, 100.0f, 100.0f));
    CHECK(!Spells::TotemPointUsable(true, 105.5f, 100.0f));
    CHECK(!Spells::TotemPointUsable(true, 94.0f, 100.0f));
}

TEST(ShamanTotemPlacement_TheCastWithNoDestinationKeepsTwoYards)
{
    CHECK(Spells::kTotemFallbackDistance == 2.0f);
}
