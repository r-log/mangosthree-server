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

/// Tests of spells/classes/shaman/enhancement/MaelstromWeapon.cpp: the three check-proc rows it registers (51528, 51529,
/// 51530), in the game's table too; what the row refuses (Stormstrike's own cast, which the rows' hit-without-damage flag
/// would admit) and leaves to the engine (a white swing, the four hits, any other spell); what the row answers in a
/// context; and the swing leaf both ways. Scenario 1709 counts the procs and reads the swing timer in play.

#include "TestHarness.h"
#include "spells/classes/shaman/enhancement/MaelstromWeapon.h"
#include "spells/SpellScriptHooks.h"
#include "spells/data/SpellMgr.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/shaman/ShamanTestHelpers.h"

#include <cstddef>

using namespace ShamanTests;

namespace
{
    uint32 const MAELSTROM_ONE = 51528;
    uint32 const MAELSTROM_TWO = 51529;
    uint32 const MAELSTROM_THREE = 51530;
    uint32 const STORMSTRIKE = 17364;
    uint32 const STORMSTRIKE_MAIN_HAND = 32175;
    uint32 const STORMSTRIKE_OFF_HAND = 32176;
    uint32 const LAVA_LASH = 60103;
    uint32 const PRIMAL_STRIKE = 73899;

    /// What the check-proc row of rank `rank`, run for a bare owner at an event of `procSpell` (0 for none) with the extra
    /// flags `extra`, answers: 0 for Return(false), 1 for Return(true), -1 for Continue.
    int CheckAnswer(SpellHandlerRegistry& registry, uint32 rank, uint32 procSpell, uint32 extra)
    {
        BareCreature owner;
        SpellRowStorage auraStorage;
        SpellEntry const& aura = SpellRow(auraStorage, rank);
        SpellRowStorage eventStorage;
        SpellEntry const* event = procSpell ? &SpellRow(eventStorage, procSpell) : NULL;
        HolderStorage holderStorage;
        CheckProcContext ctx(owner, NULL, aura, AuraHandle(EmptyHolder(holderStorage)), event, PROC_FLAG_SUCCESSFUL_MELEE_SPELL_HIT,
                             extra, 100);
        SpellHandlerOutcome<bool> const outcome = registry.Dispatch<CheckProcHook>(rank, ctx);
        if (!outcome.IsReturn())
        {
            return -1;
        }
        return outcome.GetValue() ? 1 : 0;
    }
}

TEST(ShamanMaelstromWeapon_TheFileHoldsItsThreeRowsInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Shaman::RegisterMaelstromWeapon(registry), uint32(3));
    CHECK_EQ(registry.Count(), std::size_t(3));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(CheckProcHook::Key), std::size_t(3));
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    for (uint32 rank : { MAELSTROM_ONE, MAELSTROM_TWO, MAELSTROM_THREE })
    {
        CHECK(registry.Find<CheckProcHook>(rank) != NULL);
        CHECK(game.Find<CheckProcHook>(rank) == registry.Find<CheckProcHook>(rank));
    }
    // The ranks share one body, and the buff (53817) and Stormstrike hold no row of this file.
    CHECK(registry.Find<CheckProcHook>(MAELSTROM_ONE) == registry.Find<CheckProcHook>(MAELSTROM_TWO));
    CHECK(registry.Find<CheckProcHook>(MAELSTROM_TWO) == registry.Find<CheckProcHook>(MAELSTROM_THREE));
    CHECK(registry.Find<CheckProcHook>(53817) == NULL);
    CHECK(registry.Find<CheckProcHook>(STORMSTRIKE) == NULL);
}

TEST(ShamanMaelstromWeapon_StormstrikesOwnCastIsRefusedAndNothingElseIs)
{
    CHECK(!Shaman::MaelstromAdmits(STORMSTRIKE));
    // A white swing (no spell), Stormstrike's two hits, Lava Lash, Primal Strike and the shaman's other spells.
    for (uint32 spellId : { 0u, STORMSTRIKE_MAIN_HAND, STORMSTRIKE_OFF_HAND, LAVA_LASH, PRIMAL_STRIKE, 403u, 8050u, 25504u })
    {
        CHECK(Shaman::MaelstromAdmits(spellId));
    }
}

TEST(ShamanMaelstromWeapon_EachRankAnswersFalseForStormstrikeAndContinueForTheRest)
{
    SpellHandlerRegistry registry;
    Shaman::RegisterMaelstromWeapon(registry);
    for (uint32 rank : { MAELSTROM_ONE, MAELSTROM_TWO, MAELSTROM_THREE })
    {
        // Stormstrike's own cast, at its hit and at its end: Return(false).
        CHECK_EQ(CheckAnswer(registry, rank, STORMSTRIKE, PROC_EX_NORMAL_HIT | PROC_EX_HIT_WITHOUT_DAMAGE), 0);
        CHECK_EQ(CheckAnswer(registry, rank, STORMSTRIKE, PROC_EX_CAST_END), 0);
    }
}

TEST(ShamanMaelstromWeapon_ASwingAndTheFourHitsAreLeftToTheRowsAndTheEngine)
{
    SpellHandlerRegistry registry;
    Shaman::RegisterMaelstromWeapon(registry);
    for (uint32 rank : { MAELSTROM_ONE, MAELSTROM_TWO, MAELSTROM_THREE })
    {
        // A white swing, an absorbed one (no damage, the hit-without-damage flag), and each of the four hits: Continue,
        // so the rows' PPM and the weapon test decide.
        CHECK_EQ(CheckAnswer(registry, rank, 0, PROC_EX_NORMAL_HIT), -1);
        CHECK_EQ(CheckAnswer(registry, rank, 0, PROC_EX_NORMAL_HIT | PROC_EX_ABSORB | PROC_EX_HIT_WITHOUT_DAMAGE), -1);
        CHECK_EQ(CheckAnswer(registry, rank, 0, PROC_EX_CRITICAL_HIT), -1);
        for (uint32 spellId : { STORMSTRIKE_MAIN_HAND, STORMSTRIKE_OFF_HAND, LAVA_LASH, PRIMAL_STRIKE })
        {
            CHECK_EQ(CheckAnswer(registry, rank, spellId, PROC_EX_NORMAL_HIT), -1);
            CHECK_EQ(CheckAnswer(registry, rank, spellId, PROC_EX_CRITICAL_HIT), -1);
        }
    }
}

TEST(ShamanMaelstromWeapon_AnotherSpellsEventIsLeftToTheEngine)
{
    SpellHandlerRegistry registry;
    Shaman::RegisterMaelstromWeapon(registry);
    // Lightning Bolt (403), Flame Shock (8050), Windfury's attack (25504) and Lightning Shield's orb (26364).
    for (uint32 spellId : { 403u, 8050u, 25504u, 26364u })
    {
        CHECK_EQ(CheckAnswer(registry, MAELSTROM_THREE, spellId, PROC_EX_NORMAL_HIT), -1);
    }
}

TEST(ShamanMaelstromWeapon_AHeldAffectedAuraKeepsTheSwingAndNoneDoesNot)
{
    CHECK(Shaman::MaelstromKeepsSwing(true));
    CHECK(!Shaman::MaelstromKeepsSwing(false));
}
