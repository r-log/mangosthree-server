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

/// Tests of spells/classes/shaman/elemental/LavaSurge.cpp: the two rows it registers on each rank (77755, 77756), in the
/// game's table too; the events the talent takes (a periodic hit of Flame Shock, nothing else); the check-proc row that
/// goes on to the engine's checks for them (Continue) and refuses the rest (Return(false)); and the on-proc row's refusal
/// of an effect that is not its own. Scenario 1689 records the resets in play.

#include "support/TestHarness.h"
#include "spells/classes/shaman/elemental/LavaSurge.h"
#include "spells/SpellCooldownMgr.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/data/SpellMgr.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "game/spells/classes/shaman/ShamanTestHelpers.h"

#include <cstddef>

using namespace ShamanTests;

namespace
{
    uint32 const LAVA_SURGE_ONE = 77755;
    uint32 const LAVA_SURGE_TWO = 77756;
    uint32 const FLAME_SHOCK = 8050;

    /// What the check-proc row of `rank`, run at an event of `procSpell` (0 for none) with the flags `flags`, answers: 1 for
    /// Return(true), 0 for Return(false), -1 for anything else (a Continue).
    int CheckAnswer(SpellHandlerRegistry& registry, uint32 rank, uint32 procSpell, uint32 flags)
    {
        BareCreature owner;
        SpellRowStorage auraStorage;
        SpellEntry const& aura = SpellRow(auraStorage, rank);
        SpellRowStorage eventStorage;
        SpellEntry const* event = procSpell ? &SpellRow(eventStorage, procSpell) : NULL;
        HolderStorage holderStorage;
        CheckProcContext ctx(owner, NULL, aura, AuraHandle(EmptyHolder(holderStorage)), event, flags, PROC_EX_NORMAL_HIT,
                             100);
        SpellHandlerOutcome<bool> const outcome = registry.Dispatch<CheckProcHook>(rank, ctx);
        if (!outcome.IsReturn())
        {
            return -1;
        }
        return outcome.GetValue() ? 1 : 0;
    }
}

TEST(ShamanLavaSurge_TheFileHoldsItsFourRowsInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Shaman::RegisterLavaSurge(registry), uint32(4));
    CHECK_EQ(registry.Count(), std::size_t(4));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(CheckProcHook::Key), std::size_t(2));
    CHECK_EQ(registry.CountAt(OnProcHook::Key), std::size_t(2));
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    for (uint32 rank : { LAVA_SURGE_ONE, LAVA_SURGE_TWO })
    {
        CHECK(registry.Find<CheckProcHook>(rank) != NULL);
        CHECK(registry.Find<OnProcHook>(rank) != NULL);
        CHECK(game.Find<CheckProcHook>(rank) == registry.Find<CheckProcHook>(rank));
        CHECK(game.Find<OnProcHook>(rank) == registry.Find<OnProcHook>(rank));
    }
}

TEST(ShamanLavaSurge_OnlyAPeriodicHitOfFlameShockIsTheTalents)
{
    CHECK(Shaman::LavaSurgeProcs(FLAME_SHOCK, PROC_FLAG_ON_DO_PERIODIC));
    // A hit of Flame Shock (its cast, not a tick), another periodic spell, a melee event and no spell are not.
    CHECK(!Shaman::LavaSurgeProcs(FLAME_SHOCK, PROC_FLAG_SUCCESSFUL_NEGATIVE_SPELL_HIT));
    CHECK(!Shaman::LavaSurgeProcs(FLAME_SHOCK, 0));
    CHECK(!Shaman::LavaSurgeProcs(172, PROC_FLAG_ON_DO_PERIODIC));
    CHECK(!Shaman::LavaSurgeProcs(61882, PROC_FLAG_ON_DO_PERIODIC));
    CHECK(!Shaman::LavaSurgeProcs(0, PROC_FLAG_ON_DO_PERIODIC));
}

TEST(ShamanLavaSurge_TheCheckRowGoesOnForATickOfFlameShockAndRefusesEveryOtherEvent)
{
    SpellHandlerRegistry registry;
    Shaman::RegisterLavaSurge(registry);
    for (uint32 rank : { LAVA_SURGE_ONE, LAVA_SURGE_TWO })
    {
        // Continue (-1) for the tick: the engine's own checks still run; never Return(true).
        CHECK_EQ(CheckAnswer(registry, rank, FLAME_SHOCK, PROC_FLAG_ON_DO_PERIODIC), -1);
        // Return(false) (0) for a hit of the same spell, another dot and an event with no spell.
        CHECK_EQ(CheckAnswer(registry, rank, FLAME_SHOCK, PROC_FLAG_SUCCESSFUL_NEGATIVE_SPELL_HIT), 0);
        CHECK_EQ(CheckAnswer(registry, rank, 172, PROC_FLAG_ON_DO_PERIODIC), 0);
        CHECK_EQ(CheckAnswer(registry, rank, 0, PROC_FLAG_ON_DO_PERIODIC), 0);
    }
}

TEST(ShamanLavaSurge_TheOnProcRowLeavesAnEffectThatIsNotTheFirstToTheEngine)
{
    SpellHandlerRegistry registry;
    Shaman::RegisterLavaSurge(registry);
    BareCreature owner;
    SpellRowStorage auraStorage;
    SpellEntry const& aura = SpellRow(auraStorage, LAVA_SURGE_TWO);
    SpellRowStorage eventStorage;
    SpellEntry const& event = SpellRow(eventStorage, FLAME_SHOCK);
    HolderStorage holderStorage;
    SpellCooldownMgr cooldowns;
    OnProcContext ctx(owner, NULL, aura, EFFECT_INDEX_1, AuraHandle(EmptyHolder(holderStorage)), &event,
                      PROC_FLAG_ON_DO_PERIODIC, PROC_EX_NORMAL_HIT, 100, 0, ObjectGuid(), 0, NULL, cooldowns);
    CHECK(registry.Dispatch<OnProcHook>(LAVA_SURGE_TWO, ctx).IsContinue());
    CHECK(owner.Auras().GetSpellAuraHolderMap().empty());
}
