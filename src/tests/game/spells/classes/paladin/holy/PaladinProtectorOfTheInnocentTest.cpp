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

/// Tests of spells/classes/paladin/holy/ProtectorOfTheInnocent.cpp: the three check-proc rows it registers (one body
/// for the ranks 20138, 20139 and 20140), in the game's table too; the leaf ProtectorAnswers for every spell the
/// talent's text names and for the ones it does not; and what the row answers for an event with no healed unit, the
/// paladin himself as the healed unit, a miss, a tick and the Holy Radiance heal on a unit that holds none of the
/// paladin's Holy Radiance. The heal in play, the unit Holy Radiance names and the crit are scenarios 2130 to 2132's.

#include "support/TestHarness.h"
#include "spells/classes/paladin/holy/ProtectorOfTheInnocent.h"
#include "spells/data/SpellMgr.h"
#include "spells/data/tables/HealTables.h"
#include "spells/data/tables/StackingTables.h"
#include "game/spells/classes/paladin/PaladinTestHelpers.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/CheckProcHook.h"

#include <cstddef>

using namespace PaladinTests;

namespace
{
    uint32 const RANKS[] = { 20138, 20139, 20140 };
    uint32 const HOLY_RADIANCE = 82327;

    /// The heals the talent's text names: Lay on Hands, Holy Light, Flash of Light, Holy Shock's heal, Divine Light and
    /// Word of Glory.
    uint32 const NAMED[] = { 633, 635, 19750, 25914, 82326, 85673 };

    bool Dispatches(SpellHandlerRegistry& registry, uint32 rank, Unit const& owner, Unit const* victim, uint32 healSpell,
                    uint32 procFlag, uint32 procEx)
    {
        SpellRowStorage rankStorage;
        SpellRowStorage healStorage;
        HolderStorage holderStorage;
        SpellEntry const& rankRow = SpellRow(rankStorage, rank);
        SpellEntry const& heal = SpellRow(healStorage, healSpell);
        CheckProcContext ctx(owner, victim, rankRow, AuraHandle(EmptyHolder(holderStorage)), &heal, procFlag, procEx, 0);
        SpellHandlerOutcome<bool> const outcome = registry.Dispatch<CheckProcHook>(rank, ctx);
        return outcome.IsReturn() && outcome.GetValue();
    }
}

TEST(PaladinProtectorOfTheInnocent_TheFileHoldsItsThreeRowsInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Paladin::RegisterProtectorOfTheInnocent(registry), uint32(3));
    CHECK_EQ(registry.Count(), std::size_t(3));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(CheckProcHook::Key), std::size_t(3));
    for (uint32 rank : RANKS)
    {
        CHECK(registry.Find<CheckProcHook>(rank) != NULL);
        CHECK(SpellHandlerRegistry::Game().Find<CheckProcHook>(rank) == registry.Find<CheckProcHook>(rank));
    }
    CHECK(registry.Find<CheckProcHook>(RANKS[0]) == registry.Find<CheckProcHook>(RANKS[2]));

    // The heals the ranks trigger have no row of their own
    for (uint32 heal : { 94286u, 94288u, 94289u })
    {
        CHECK(SpellHandlerRegistry::Game().Find<CheckProcHook>(heal) == NULL);
    }
}

TEST(PaladinProtectorOfTheInnocent_EveryNamedHealOnAnotherUnitThatLandedAnswers)
{
    for (uint32 spell : NAMED)
    {
        CHECK(Paladin::ProtectorAnswers(spell, true, true, false, false));
        CHECK(Paladin::ProtectorAnswers(spell, true, true, false, true));
    }
}

TEST(PaladinProtectorOfTheInnocent_HolyRadianceAnswersForTheUnitItNamedAlone)
{
    CHECK(Paladin::ProtectorAnswers(HOLY_RADIANCE, true, true, false, true));
    CHECK(!Paladin::ProtectorAnswers(HOLY_RADIANCE, true, true, false, false));
}

TEST(PaladinProtectorOfTheInnocent_NoHealOnHimselfAMissOrATickAnswers)
{
    for (uint32 spell : NAMED)
    {
        CHECK(!Paladin::ProtectorAnswers(spell, false, true, false, true));
        CHECK(!Paladin::ProtectorAnswers(spell, true, false, false, true));
        CHECK(!Paladin::ProtectorAnswers(spell, true, true, true, true));
    }
    CHECK(!Paladin::ProtectorAnswers(HOLY_RADIANCE, false, true, false, true));
    CHECK(!Paladin::ProtectorAnswers(HOLY_RADIANCE, true, false, false, true));
    CHECK(!Paladin::ProtectorAnswers(HOLY_RADIANCE, true, true, true, true));
}

TEST(PaladinProtectorOfTheInnocent_LightOfDawnBeaconsCopyAndThePulsesAreRefused)
{
    // Light of Dawn (85222), Beacon of Light's copy (53652), Holy Radiance's pulse (86452), Protector's own heals
    // (94286, 94288, 94289), Enlightened Judgements' (87188), Holy Shock's strike (25912), Holy Shock itself (20473)
    // and 0 are no targeted heal of the named list
    for (uint32 spell : { 85222u, 53652u, 86452u, 94286u, 94288u, 94289u, 87188u, 25912u, 20473u, 0u })
    {
        CHECK(!Paladin::ProtectorAnswers(spell, true, true, false, true));
    }
}

TEST(PaladinProtectorOfTheInnocent_TheRowRefusesAnEventWithNoHealedUnitTheHolderAsTheHealedUnitAMissAndATick)
{
    SpellHandlerRegistry registry;
    Paladin::RegisterProtectorOfTheInnocent(registry);
    BareCreature paladin;
    paladin.Be(50249, 2);
    BareCreature friendUnit;
    friendUnit.Be(50249, 3);

    for (uint32 rank : RANKS)
    {
        // a heal on another unit that landed
        CHECK(Dispatches(registry, rank, paladin, &friendUnit, 19750, PROC_FLAG_SUCCESSFUL_POSITIVE_SPELL,
                         PROC_EX_NORMAL_HIT));
        CHECK(Dispatches(registry, rank, paladin, &friendUnit, 635, PROC_FLAG_SUCCESSFUL_POSITIVE_SPELL,
                         PROC_EX_CRITICAL_HIT));

        // no healed unit, the paladin himself, a miss or the cast end, a tick
        CHECK(!Dispatches(registry, rank, paladin, NULL, 19750, PROC_FLAG_SUCCESSFUL_POSITIVE_SPELL, PROC_EX_NORMAL_HIT));
        CHECK(!Dispatches(registry, rank, paladin, &paladin, 19750, PROC_FLAG_SUCCESSFUL_POSITIVE_SPELL,
                          PROC_EX_NORMAL_HIT));
        CHECK(!Dispatches(registry, rank, paladin, &friendUnit, 19750, PROC_FLAG_SUCCESSFUL_POSITIVE_SPELL, 0));
        CHECK(!Dispatches(registry, rank, paladin, &friendUnit, 19750, PROC_FLAG_SUCCESSFUL_POSITIVE_SPELL,
                          PROC_EX_CAST_END));
        CHECK(!Dispatches(registry, rank, paladin, &friendUnit, 85673,
                          PROC_FLAG_SUCCESSFUL_POSITIVE_SPELL | PROC_FLAG_ON_DO_PERIODIC, PROC_EX_NORMAL_HIT));

        // Light of Dawn, the Beacon's copy, and Holy Radiance on a unit that holds none of the paladin's
        CHECK(!Dispatches(registry, rank, paladin, &friendUnit, 85222, PROC_FLAG_SUCCESSFUL_POSITIVE_SPELL,
                          PROC_EX_NORMAL_HIT));
        CHECK(!Dispatches(registry, rank, paladin, &friendUnit, 53652, PROC_FLAG_SUCCESSFUL_POSITIVE_SPELL,
                          PROC_EX_NORMAL_HIT));
        CHECK(!Dispatches(registry, rank, paladin, &friendUnit, HOLY_RADIANCE, PROC_FLAG_SUCCESSFUL_POSITIVE_SPELL,
                          PROC_EX_NORMAL_HIT));
    }
}

TEST(PaladinProtectorOfTheInnocent_TheHealsAreTakenAsSpellHealsAndNotAsSeals)
{
    for (uint32 heal : { 94286u, 94288u, 94289u })
    {
        CHECK(Spells::HealActsAsSpellHeal(heal));
        CHECK_EQ(int(Spells::PaladinSpellSpecific(heal)), int(SPELL_NORMAL));
    }
}
