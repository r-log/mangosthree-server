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

/// Tests of spells/classes/paladin/holy/TowerOfRadiance.cpp: the six rows it registers (a check-proc and an on-proc row
/// for each of the three ranks 84800, 85511 and 85512), in the game's table too, and what the check row refuses without
/// asking for a roll: an event with no healed unit, the cast-end event of a heal, and a healed unit that holds no Beacon
/// of Light (53563) from the paladin. The proc in play, the chance of each rank and the Holy Power are scenario
/// 2109's.

#include "support/TestHarness.h"
#include "spells/classes/paladin/holy/TowerOfRadiance.h"
#include "spells/data/SpellMgr.h"
#include "spells/data/tables/HealTables.h"
#include "game/spells/classes/paladin/PaladinTestHelpers.h"
#include "spells/SpellCooldownMgr.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/OnProcHook.h"

#include <cstddef>

using namespace PaladinTests;

namespace
{
    uint32 const RANKS[] = { 84800, 85511, 85512 };
    uint32 const FLASH_OF_LIGHT = 19750;
}

TEST(PaladinTowerOfRadiance_TheFileHoldsItsSixRowsInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Paladin::RegisterTowerOfRadiance(registry), uint32(6));
    CHECK_EQ(registry.Count(), std::size_t(6));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(CheckProcHook::Key), std::size_t(3));
    CHECK_EQ(registry.CountAt(OnProcHook::Key), std::size_t(3));
    for (uint32 rank : RANKS)
    {
        CHECK(registry.Find<CheckProcHook>(rank) != NULL);
        CHECK(registry.Find<OnProcHook>(rank) != NULL);
        CHECK(SpellHandlerRegistry::Game().Find<CheckProcHook>(rank) == registry.Find<CheckProcHook>(rank));
        CHECK(SpellHandlerRegistry::Game().Find<OnProcHook>(rank) == registry.Find<OnProcHook>(rank));
    }
    // The three ranks share one body each, and the energize 88852 has no row of its own.
    CHECK(registry.Find<CheckProcHook>(RANKS[0]) == registry.Find<CheckProcHook>(RANKS[2]));
    CHECK(registry.Find<OnProcHook>(RANKS[0]) == registry.Find<OnProcHook>(RANKS[2]));
    CHECK(registry.Find<OnProcHook>(88852) == NULL);
}

TEST(PaladinTowerOfRadiance_TheCheckRefusesAnEventThatIsNotAHealOnTheBeaconsHolder)
{
    SpellHandlerRegistry registry;
    Paladin::RegisterTowerOfRadiance(registry);
    BareCreature paladin;
    paladin.Be(50249, 2);
    BareCreature friendUnit;
    friendUnit.Be(50249, 3);
    HolderStorage holderStorage;
    SpellAuraHolder& holder = EmptyHolder(holderStorage);
    SpellRowStorage rankStorage;
    SpellRowStorage healStorage;
    SpellEntry const& heal = SpellRow(healStorage, FLASH_OF_LIGHT);

    for (uint32 rank : RANKS)
    {
        SpellEntry const& rankRow = SpellRow(rankStorage, rank);

        // no healed unit
        CheckProcContext noVictim(paladin, NULL, rankRow, AuraHandle(holder), &heal, PROC_FLAG_SUCCESSFUL_POSITIVE_SPELL,
                                  PROC_EX_NORMAL_HIT, 0);
        SpellHandlerOutcome<bool> outcome = registry.Dispatch<CheckProcHook>(rank, noVictim);
        CHECK(outcome.IsReturn());
        CHECK(!outcome.GetValue());

        // the cast-end event of a heal: the row takes only the hit
        CheckProcContext castEnd(paladin, &friendUnit, rankRow, AuraHandle(holder), &heal,
                                 PROC_FLAG_SUCCESSFUL_POSITIVE_SPELL, PROC_EX_CAST_END, 0);
        outcome = registry.Dispatch<CheckProcHook>(rank, castEnd);
        CHECK(outcome.IsReturn());
        CHECK(!outcome.GetValue());

        // a healed unit with no Beacon of Light from the paladin
        CheckProcContext noBeacon(paladin, &friendUnit, rankRow, AuraHandle(holder), &heal,
                                  PROC_FLAG_SUCCESSFUL_POSITIVE_SPELL, PROC_EX_NORMAL_HIT, 0);
        outcome = registry.Dispatch<CheckProcHook>(rank, noBeacon);
        CHECK(outcome.IsReturn());
        CHECK(!outcome.GetValue());
    }
}

TEST(PaladinTowerOfRadiance_TheBeaconAuraIsTheTalentsOwn)
{
    CHECK_EQ(Spells::BeaconAura(), uint32(53563));
}

TEST(PaladinTowerOfRadiance_OnlyTheFirstEffectProcsAndTheModifierNever)
{
    SpellHandlerRegistry registry;
    Paladin::RegisterTowerOfRadiance(registry);
    BareCreature paladin;
    paladin.Be(50249, 2);
    BareCreature friendUnit;
    friendUnit.Be(50249, 3);
    SpellRowStorage healStorage;
    SpellEntry const& heal = SpellRow(healStorage, FLASH_OF_LIGHT);

    // Effect 1 is the flat modifier on Holy Radiance's energize (aura 107): the row answers CANT_TRIGGER for it on every
    // rank, so no second energize comes of a proc.
    for (uint32 rank : RANKS)
    {
        SpellRowStorage rankStorage;
        SpellEntry const& rankRow = SpellRow(rankStorage, rank);
        HolderStorage holderStorage;
        SpellCooldownMgr cooldowns;
        OnProcContext ctx(paladin, &friendUnit, rankRow, EFFECT_INDEX_1, AuraHandle(EmptyHolder(holderStorage)), &heal,
                          PROC_FLAG_SUCCESSFUL_POSITIVE_SPELL, PROC_EX_NORMAL_HIT, 100, 1, ObjectGuid(), 0, NULL,
                          cooldowns);
        SpellHandlerOutcome<SpellAuraProcResult> const outcome = registry.Dispatch<OnProcHook>(rank, ctx);
        CHECK(outcome.IsReturn());
        CHECK(outcome.GetValue() == SPELL_AURA_PROC_CANT_TRIGGER);
    }
}
