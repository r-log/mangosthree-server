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

/// Tests of priest/BlessedRecovery.cpp: the three proc rows it registers on Blessed Recovery's ranks (27811, 27815,
/// 27816), one body, in the game's table too, the base point of the heal over time they cast (a third of the rank's
/// percent of the damage plus what the running heal holds) and the proc of another effect type, which goes on to the
/// engine's handler. The cast needs a map, so nothing here reaches one: with the spell store lacking the rank's heal
/// the proc ends at the store check. The scripts run on bare Creatures (update fields allocated; no world, map,
/// template or AI).

#include "support/TestHarness.h"
#include "spells/classes/priest/BlessedRecovery.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/auras/SpellAuras.h"
#include "spells/data/tables/ProcTables.h"
#include "game/spells/classes/priest/PriestTestHelpers.h"

#include <cstddef>

using namespace PriestTests;

namespace
{
    uint32 const BLESSED_RECOVERY[] = { 27811, 27815, 27816 };
}

TEST(PriestBlessedRecovery_TheFileHoldsOneProcBodyOnItsThreeRanksInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Priest::RegisterBlessedRecovery(registry), uint32(3));
    CHECK_EQ(registry.Count(), std::size_t(3));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(OnProcHook::Key), std::size_t(3));
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    for (uint32 spellId : BLESSED_RECOVERY)
    {
        CHECK(registry.Find<OnProcHook>(spellId) == registry.Find<OnProcHook>(27811));
        CHECK(registry.Find<OnProcHook>(spellId) != NULL);
        CHECK(game.Find<OnProcHook>(spellId) == registry.Find<OnProcHook>(spellId));
        CHECK(GetBlessedRecoveryProcSpell(spellId) != 0);
    }
}

TEST(PriestBlessedRecovery_TheHealHoldsAThirdOfThePercentOfTheDamageAndTheRunningHeal)
{
    CHECK_EQ(Priest::BlessedRecoveryPoints(3000, 50, 0), int32(500));
    CHECK_EQ(Priest::BlessedRecoveryPoints(3000, 50, 120), int32(620));
    // The fractions are dropped step by step: 50% of 1001 is 500, a third of it 166.
    CHECK_EQ(Priest::BlessedRecoveryPoints(1001, 50, 0), int32(166));
    CHECK_EQ(Priest::BlessedRecoveryPoints(0, 50, 30), int32(30));
}

TEST(PriestBlessedRecovery_AProcWithNoStoredHealEndsAtTheStoreAndAnotherEffectGoesOnToTheEngine)
{
    AddPriestProcEffectRows();
    SpellHandlerRegistry registry;
    Priest::RegisterBlessedRecovery(registry);
    BareCreature owner;
    for (uint32 spellId : BLESSED_RECOVERY)
    {
        SpellHandlerOutcome<SpellAuraProcResult> proc = DispatchProc(registry, owner, spellId, EFFECT_INDEX_0, NULL,
                                                                     NULL, 900, 50);
        CHECK(proc.IsReturn());
        CHECK_EQ(int(proc.GetValue()), int(SPELL_AURA_PROC_FAILED));
        CHECK(DispatchProc(registry, owner, spellId, EFFECT_INDEX_1, NULL, NULL, 900, 50).IsContinue());
    }
    CHECK(owner.Auras().GetSpellAuraHolderMap().empty());
}
