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

#include "support/TestHarness.h"
#include "data/dbc/DBCStructure.h"
#include "data/dbc/SharedDefines.h"
#include "spells/classes/rogue/combat/CombatPotency.h"
#include "spells/classes/rogue/combat/MainGauche.h"
#include "spells/data/tables/ProcTables.h"
#include "spells/data/tables/StackingTables.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/hooks/AfterHitHook.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/OnProcHook.h"
#include "support/SpellHandlerGolden.h"

#include <utility>

/**
 * @file RogueMainGaucheTest.cpp
 * @brief Main Gauche's and Combat Potency's rows and rules, and Blade Twisting's two dazes beside their icon mates.
 */

namespace
{
    /// A spell row with the id, Attributes and Ex3 of the 4.3.4 client.
    struct Client
    {
        uint32 id;
        uint32 attributes;
        uint32 ex3;
    };

    alignas(SpellEntry) unsigned char s_bytes[sizeof(SpellEntry)] = {};

    SpellEntry const* Row(Client const& spell)
    {
        SpellEntry* row = reinterpret_cast<SpellEntry*>(s_bytes);
        row->ID = spell.id;
        row->Attributes = spell.attributes;
        row->AttributesExC = spell.ex3;
        return row;
    }
}

TEST(RogueMainGauche_HasItsRows)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Rogue::RegisterMainGauche(registry), uint32(3));
    CHECK_EQ(registry.Count(), std::size_t(3));
    CHECK(SpellHandlerRegistry::Game().Find<CheckProcHook>(76806) != NULL);
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(CheckProcHook::Key), uint32(76806))));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(OnProcHook::Key), uint32(76806))));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AfterHitHook::Key), uint32(86392))));
    CHECK_EQ(Rogue::MAIN_GAUCHE, uint32(76806));
    CHECK_EQ(Rogue::MAIN_GAUCHE_STRIKE, uint32(86392));
}

TEST(RogueMainGauche_AWhiteMainHandSwingAndTheMainHandAbilitiesStartIt)
{
    CHECK(Rogue::StartsMainGauche(NULL, false));
    CHECK(!Rogue::StartsMainGauche(NULL, true));

    // Sinister Strike, Revealing Strike, Eviscerate, Envenom, Rupture, Expose Armor, Kidney Shot, Backstab, Ambush,
    // Hemorrhage, Mutilate's main hand and Killing Spree's
    Client const starts[] =
    {
        { 1752, 0x00050010, 0x00000400 }, { 84617, 0x00050010, 0x00000402 }, { 2098, 0x00050010, 0x00000400 },
        { 32645, 0x00050010, 0x00000400 }, { 1943, 0x00050010, 0x00000400 }, { 8647, 0x00050010, 0x00000400 },
        { 408, 0x00050010, 0x00000400 }, { 53, 0x00050010, 0x00000400 }, { 8676, 0x00270010, 0x00000400 },
        { 16511, 0x04050010, 0x00000402 }, { 5374, 0x00050010, 0x00000600 }, { 57841, 0x00250010, 0x00000601 },
    };
    for (Client const& spell : starts)
    {
        CHECK(Rogue::StartsMainGauche(Row(spell), false));
    }

    // Cheap Shot, Garrote, Kick, Dismantle, Sap, Shiv and its strike, the off hands of Killing Spree and Mutilate;
    // Gouge (marked, but it ends the attack) and the strike itself
    Client const others[] =
    {
        { 1833, 0x00270010, 0x00000000 }, { 703, 0x00270010, 0x00000000 }, { 1766, 0x00050010, 0x00000000 },
        { 51722, 0x00000010, 0x00000000 }, { 6770, 0x00370010, 0x00020001 }, { 5938, 0x00250010, 0x01070000 },
        { 5940, 0x00240010, 0x41000200 }, { 57842, 0x00250010, 0x01000201 }, { 27576, 0x00050010, 0x01000200 },
        { 1776, 0x00150810, 0x0400040A }, { 86392, 0x00040010, 0x40000600 },
    };
    for (Client const& spell : others)
    {
        CHECK(!Rogue::StartsMainGauche(Row(spell), false));
    }
}

TEST(RogueMainGauche_TheStrikeStartsProcs)
{
    CHECK(TriggeredCastStartsProcs(86392));
}

TEST(RogueMainGauche_TheChanceIsTheCoefficientTimesTheMasteryPoints)
{
    CHECK_EQ(Rogue::MainGaucheChance(2.0f, 0.0f), 0.0f);
    CHECK_EQ(Rogue::MainGaucheChance(2.0f, 8.0f), 16.0f);
    CHECK_EQ(Rogue::MainGaucheChance(2.0f, 20.0f), 40.0f);
}

TEST(RogueCombatPotency_HasARowForEachRank)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Rogue::RegisterCombatPotency(registry), uint32(3));
    CHECK_EQ(registry.Count(), std::size_t(3));
    for (uint32 rank : { 35541u, 35550u, 35551u })
    {
        CHECK(SpellHandlerRegistry::Game().Find<CheckProcHook>(rank) != NULL);
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(CheckProcHook::Key), rank)));
    }
}

TEST(RogueCombatPotency_AWhiteOffHandSwingAndMainGauchesStrikeStartIt)
{
    CHECK(Rogue::StartsCombatPotency(0, true));
    CHECK(!Rogue::StartsCombatPotency(0, false));
    CHECK(Rogue::StartsCombatPotency(86392, false));
    // an off-hand ability (Killing Spree's, Shiv's strike) or a main-hand one does not
    CHECK(!Rogue::StartsCombatPotency(57842, true));
    CHECK(!Rogue::StartsCombatPotency(5940, true));
    CHECK(!Rogue::StartsCombatPotency(1752, false));
}

TEST(RogueBladeTwisting_ItsDazesStandBesideTheirIconMates)
{
    CHECK(Spells::StandsBesideIconMates(31125));
    CHECK(Spells::StandsBesideIconMates(51585));
}
