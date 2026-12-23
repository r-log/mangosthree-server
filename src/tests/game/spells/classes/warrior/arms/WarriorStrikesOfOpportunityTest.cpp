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

/// Tests of warrior/arms/StrikesOfOpportunity.cpp: the two rows it registers at Strikes of Opportunity (76838), the
/// check-proc row and the on-proc row, in the game's table too; the events the check-proc row refuses (Heroic Throw,
/// Execute, Slam and its hit, Opportunity Strike's own hit, and every off-hand cast) and lets through (a white swing of
/// either hand and every other spell); the chance, the first effect's bonus coefficient 2.2 times the mastery points to
/// the hundredth (22.66 at 10.3 points, not 22). Scenario 1893 records Opportunity Strike after a white swing and after
/// the melee abilities, with a forced roll armed for each.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "game/spells/classes/warrior/WarriorTestHelpers.h"
#include "spells/classes/warrior/arms/StrikesOfOpportunity.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/auras/SpellAuras.h"
#include "spells/data/SpellMgr.h"
#include "entities/creature/Creature.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/OnProcHook.h"

#include <cmath>
#include <cstddef>
#include <utility>

namespace
{
    // A creature with its update fields allocated and no world, map, template or AI.
    class BareCreature : public Creature
    {
        public:
            BareCreature()
            {
                _InitValues();
            }

            ~BareCreature()
            {
                delete[] m_uint32Values;
                m_uint32Values = NULL;
            }
    };

    struct SpellRowStorage
    {
        alignas(SpellEntry) unsigned char bytes[sizeof(SpellEntry)];
    };

    struct HolderStorage
    {
        alignas(SpellAuraHolder) unsigned char bytes[sizeof(SpellAuraHolder)];
    };

    // A Spell.dbc row with only its id, which the context names; it is not in the spell store.
    SpellEntry const& SpellRow(SpellRowStorage& storage, uint32 spellId)
    {
        for (unsigned char& byte : storage.bytes)
        {
            byte = 0;
        }
        SpellEntry* row = reinterpret_cast<SpellEntry*>(storage.bytes);
        row->ID = spellId;
        return *row;
    }

    // A holder's storage without its constructor, every byte 0.
    SpellAuraHolder& EmptyHolder(HolderStorage& storage)
    {
        for (unsigned char& byte : storage.bytes)
        {
            byte = 0;
        }
        return *reinterpret_cast<SpellAuraHolder*>(storage.bytes);
    }
}

TEST(WarriorStrikesOfOpportunity_TheFileHoldsTheCheckProcRowAndTheOnProcRowInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Warrior::RegisterStrikesOfOpportunity(registry), uint32(2));
    CHECK_EQ(registry.Count(), std::size_t(2));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(CheckProcHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(OnProcHook::Key), std::size_t(1));
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(game.Find<CheckProcHook>(Warrior::STRIKES_OF_OPPORTUNITY) ==
          registry.Find<CheckProcHook>(Warrior::STRIKES_OF_OPPORTUNITY));
    CHECK(game.Find<OnProcHook>(Warrior::STRIKES_OF_OPPORTUNITY) ==
          registry.Find<OnProcHook>(Warrior::STRIKES_OF_OPPORTUNITY));
    CHECK(registry.Find<CheckProcHook>(Warrior::STRIKES_OF_OPPORTUNITY) != NULL);
    CHECK(registry.Find<OnProcHook>(Warrior::STRIKES_OF_OPPORTUNITY) != NULL);
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(CheckProcHook::Key), Warrior::STRIKES_OF_OPPORTUNITY)));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(OnProcHook::Key), Warrior::STRIKES_OF_OPPORTUNITY)));
    CHECK_EQ(Warrior::STRIKES_OF_OPPORTUNITY, uint32(76838));
    CHECK_EQ(Warrior::OPPORTUNITY_STRIKE, uint32(76858));
}

TEST(WarriorStrikesOfOpportunity_HeroicThrowExecuteSlamAndItsHitAndTheStrikeItselfNeverStartItAndNoOffHandCastDoes)
{
    // Heroic Throw (57755), Execute (5308), Slam (1464) and its hit (50782) and Opportunity Strike (76858), in either
    // hand
    for (uint32 spellId : { 57755u, 5308u, 1464u, 50782u, 76858u })
    {
        CHECK(!Warrior::StrikesOfOpportunityProcsFrom(spellId, false));
        CHECK(!Warrior::StrikesOfOpportunityProcsFrom(spellId, true));
    }

    // a white swing (0), Heroic Strike (78), Cleave (845), Mortal Strike (12294), Overpower (7384), Whirlwind (1680),
    // Bladestorm's whirlwind (50622) and Colossus Smash (86346) start it from the main hand, and none of the casts from
    // the off hand
    for (uint32 spellId : { 78u, 845u, 12294u, 7384u, 1680u, 50622u, 86346u })
    {
        CHECK(Warrior::StrikesOfOpportunityProcsFrom(spellId, false));
        CHECK(!Warrior::StrikesOfOpportunityProcsFrom(spellId, true));
    }

    // a white swing (spell 0) rolls from either hand
    CHECK(Warrior::StrikesOfOpportunityProcsFrom(0, false));
    CHECK(Warrior::StrikesOfOpportunityProcsFrom(0, true));

    // the off hand's whirlwinds, Bladestorm's (95738) and Whirlwind's (44949), are off-hand events
    CHECK(!Warrior::StrikesOfOpportunityProcsFrom(95738, true));
    CHECK(!Warrior::StrikesOfOpportunityProcsFrom(44949, true));
}

TEST(WarriorStrikesOfOpportunity_TheChanceIsTheCoefficientTimesTheMasteryPointsToTheHundredth)
{
    // 2.2 a point at 10.3 points is 22.66 percent; the aura's own whole-percent amount would be 22
    float const chance = Warrior::StrikesOfOpportunityChance(2.2f, 10.3f);
    CHECK_EQ(int32(std::lround(chance * 100.0f)), int32(2266));
    CHECK(chance > 22.0f);
    CHECK_EQ(int32(std::lround(Warrior::StrikesOfOpportunityChance(2.2f, 8.0f) * 100.0f)), int32(1760));
    CHECK_EQ(int32(std::lround(Warrior::StrikesOfOpportunityChance(2.2f, 0.01f) * 1000.0f)), int32(22));

    // no mastery, or a mastery below zero, gives no chance
    CHECK(Warrior::StrikesOfOpportunityChance(2.2f, 0.0f) == 0.0f);
    CHECK(Warrior::StrikesOfOpportunityChance(2.2f, -3.0f) == 0.0f);
}

TEST(WarriorStrikesOfOpportunity_TheCheckProcRowAnswersTrueForASwingAndAMeleeAbilityAndFalseForTheRest)
{
    SpellHandlerRegistry registry;
    Warrior::RegisterStrikesOfOpportunity(registry);
    BareCreature owner;
    HolderStorage storage;
    SpellAuraHolder& holder = EmptyHolder(storage);
    SpellRowStorage auraRow;
    SpellRowStorage eventRow;
    uint32 const mainHand = PROC_FLAG_SUCCESSFUL_MELEE_HIT;
    uint32 const offHand = PROC_FLAG_SUCCESSFUL_MELEE_HIT | PROC_FLAG_SUCCESSFUL_OFFHAND_HIT;

    // a white swing of the main hand or of the off hand: let through, past the class-mask test
    {
        CheckProcContext main(owner, NULL, SpellRow(auraRow, Warrior::STRIKES_OF_OPPORTUNITY), AuraHandle(holder), NULL,
                              mainHand, PROC_EX_NORMAL_HIT, 100);
        SpellHandlerOutcome<bool> const outcome = registry.Dispatch<CheckProcHook>(Warrior::STRIKES_OF_OPPORTUNITY, main);
        CHECK(outcome.IsReturn());
        CHECK(outcome.GetValue());

        CheckProcContext off(owner, NULL, SpellRow(auraRow, Warrior::STRIKES_OF_OPPORTUNITY), AuraHandle(holder), NULL,
                             offHand, PROC_EX_NORMAL_HIT, 100);
        SpellHandlerOutcome<bool> const second = registry.Dispatch<CheckProcHook>(Warrior::STRIKES_OF_OPPORTUNITY, off);
        CHECK(second.IsReturn());
        CHECK(second.GetValue());
    }

    // an off-hand cast (Bladestorm's 95738): dropped
    {
        SpellEntry const& event = SpellRow(eventRow, 95738);
        CheckProcContext ctx(owner, NULL, SpellRow(auraRow, Warrior::STRIKES_OF_OPPORTUNITY), AuraHandle(holder), &event,
                             offHand, PROC_EX_NORMAL_HIT, 100);
        SpellHandlerOutcome<bool> const outcome = registry.Dispatch<CheckProcHook>(Warrior::STRIKES_OF_OPPORTUNITY, ctx);
        CHECK(outcome.IsReturn());
        CHECK(!outcome.GetValue());
    }

    // Mortal Strike's hit: let through; Heroic Throw's, Execute's, Slam's and its hit's and Opportunity Strike's:
    // dropped
    for (uint32 spellId : { 12294u, 57755u, 5308u, 1464u, 50782u, 76858u })
    {
        SpellEntry const& event = SpellRow(eventRow, spellId);
        CheckProcContext ctx(owner, NULL, SpellRow(auraRow, Warrior::STRIKES_OF_OPPORTUNITY), AuraHandle(holder), &event,
                             PROC_FLAG_SUCCESSFUL_MELEE_SPELL_HIT, PROC_EX_NORMAL_HIT, 100);
        SpellHandlerOutcome<bool> const outcome = registry.Dispatch<CheckProcHook>(Warrior::STRIKES_OF_OPPORTUNITY, ctx);
        CHECK(outcome.IsReturn());
        CHECK_EQ(outcome.GetValue(), spellId == 12294u);
    }
}
