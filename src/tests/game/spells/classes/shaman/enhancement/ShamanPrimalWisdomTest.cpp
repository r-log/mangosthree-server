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

/// Tests of spells/classes/shaman/enhancement/PrimalWisdom.cpp: the one check-proc row it registers (51522), in the game's
/// table too; the four hits it admits (Stormstrike's main-hand and off-hand hits, Lava Lash, Primal Strike) and what it
/// refuses (Stormstrike's own event, the cast end of a hit); and what the row answers in a context: Return(true) for a
/// hit, Return(false) for Stormstrike's own event and a cast end, and Continue for a white swing and for any other spell.
/// Scenario 1704 counts the energizes in play.

#include "support/TestHarness.h"
#include "spells/classes/shaman/enhancement/PrimalWisdom.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/data/SpellMgr.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "game/spells/classes/shaman/ShamanTestHelpers.h"

#include <cstddef>

using namespace ShamanTests;

namespace
{
    uint32 const PRIMAL_WISDOM = 51522;
    uint32 const STORMSTRIKE = 17364;
    uint32 const STORMSTRIKE_MAIN_HAND = 32175;
    uint32 const STORMSTRIKE_OFF_HAND = 32176;
    uint32 const LAVA_LASH = 60103;
    uint32 const PRIMAL_STRIKE = 73899;

    /// What the check-proc row of Primal Wisdom, run for a bare owner at an event of `procSpell` (0 for none) with the
    /// extra flags `extra`, answers: 1 for Return(true), 0 for Return(false), -1 for Continue.
    int CheckAnswer(SpellHandlerRegistry& registry, uint32 procSpell, uint32 extra)
    {
        BareCreature owner;
        SpellRowStorage auraStorage;
        SpellEntry const& aura = SpellRow(auraStorage, PRIMAL_WISDOM);
        SpellRowStorage eventStorage;
        SpellEntry const* event = procSpell ? &SpellRow(eventStorage, procSpell) : NULL;
        HolderStorage holderStorage;
        CheckProcContext ctx(owner, NULL, aura, AuraHandle(EmptyHolder(holderStorage)), event, PROC_FLAG_SUCCESSFUL_MELEE_SPELL_HIT,
                             extra, 100);
        SpellHandlerOutcome<bool> const outcome = registry.Dispatch<CheckProcHook>(PRIMAL_WISDOM, ctx);
        if (!outcome.IsReturn())
        {
            return -1;
        }
        return outcome.GetValue() ? 1 : 0;
    }
}

TEST(ShamanPrimalWisdom_TheFileHoldsItsOneRowInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Shaman::RegisterPrimalWisdom(registry), uint32(1));
    CHECK_EQ(registry.Count(), std::size_t(1));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(CheckProcHook::Key), std::size_t(1));
    CHECK(registry.Find<CheckProcHook>(PRIMAL_WISDOM) != NULL);
    // Its energize (63375) and the abilities it names hold no row of this file.
    CHECK(registry.Find<CheckProcHook>(63375) == NULL);
    CHECK(registry.Find<CheckProcHook>(STORMSTRIKE) == NULL);
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(game.Find<CheckProcHook>(PRIMAL_WISDOM) == registry.Find<CheckProcHook>(PRIMAL_WISDOM));
}

TEST(ShamanPrimalWisdom_TheFourHitsAreAdmittedAtTheirHit)
{
    for (uint32 spellId : { STORMSTRIKE_MAIN_HAND, STORMSTRIKE_OFF_HAND, LAVA_LASH, PRIMAL_STRIKE })
    {
        CHECK(Shaman::PrimalWisdomAdmits(spellId, false));
        CHECK(!Shaman::PrimalWisdomRefuses(spellId, false));
        // The end of the cast is refused, never admitted.
        CHECK(!Shaman::PrimalWisdomAdmits(spellId, true));
        CHECK(Shaman::PrimalWisdomRefuses(spellId, true));
    }
}

TEST(ShamanPrimalWisdom_StormstrikesOwnEventIsRefusedAtBothMoments)
{
    CHECK(!Shaman::PrimalWisdomAdmits(STORMSTRIKE, false));
    CHECK(!Shaman::PrimalWisdomAdmits(STORMSTRIKE, true));
    CHECK(Shaman::PrimalWisdomRefuses(STORMSTRIKE, false));
    CHECK(Shaman::PrimalWisdomRefuses(STORMSTRIKE, true));
}

TEST(ShamanPrimalWisdom_AWhiteSwingAndOtherSpellsAreLeftToTheEngine)
{
    // A white swing has no spell (0); Lightning Bolt (403), Flame Shock (8050), Windfury's attack (25504) and Lightning
    // Shield's orb (26364) are not the talent's, so the aura's own mask and rules decide them.
    for (uint32 spellId : { 0u, 403u, 8050u, 25504u, 26364u })
    {
        CHECK(!Shaman::PrimalWisdomAdmits(spellId, false));
        CHECK(!Shaman::PrimalWisdomAdmits(spellId, true));
        CHECK(!Shaman::PrimalWisdomRefuses(spellId, false));
        CHECK(!Shaman::PrimalWisdomRefuses(spellId, true));
    }
}

TEST(ShamanPrimalWisdom_TheRowAnswersTrueFalseOrContinueByTheEvent)
{
    SpellHandlerRegistry registry;
    Shaman::RegisterPrimalWisdom(registry);
    // A hit of each of the four: Return(true), so the aura's mask, which names none of them, does not refuse it.
    for (uint32 spellId : { STORMSTRIKE_MAIN_HAND, STORMSTRIKE_OFF_HAND, LAVA_LASH, PRIMAL_STRIKE })
    {
        CHECK_EQ(CheckAnswer(registry, spellId, PROC_EX_NORMAL_HIT), 1);
        CHECK_EQ(CheckAnswer(registry, spellId, PROC_EX_CRITICAL_HIT), 1);
        CHECK_EQ(CheckAnswer(registry, spellId, PROC_EX_CAST_END), 0);
    }
    // Stormstrike's own cast, at its hit and at its end: Return(false).
    CHECK_EQ(CheckAnswer(registry, STORMSTRIKE, PROC_EX_NORMAL_HIT), 0);
    CHECK_EQ(CheckAnswer(registry, STORMSTRIKE, PROC_EX_CAST_END), 0);
    // A white swing and another spell: Continue.
    CHECK_EQ(CheckAnswer(registry, 0, PROC_EX_NORMAL_HIT), -1);
    CHECK_EQ(CheckAnswer(registry, 403, PROC_EX_NORMAL_HIT), -1);
}
