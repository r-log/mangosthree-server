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

/// Tests of the mage's Invocation, the script of spells/classes/mage/arcane/Invocation.cpp:
/// its leaves and its rows at the hooks it registers them on, as the client's data holds the spells
/// they name.

#include "support/TestHarness.h"
#include "spells/classes/mage/Mage.h"
#include "spells/classes/mage/arcane/Invocation.h"
#include "spells/data/SpellMgr.h"
#include "game/spells/classes/mage/MageTestHelpers.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/OnProcHook.h"

using namespace MageTests;

TEST(MageScripts_InvocationGrantsOnlyForACounterspellThatInterruptedACast)
{
    // The fact a hit's interrupt effect gives its proc event: PROC_EX_INTERRUPT, alone or beside the hit's kind.
    CHECK(SpellMgr::InterruptedACast(PROC_EX_INTERRUPT));
    CHECK(SpellMgr::InterruptedACast(PROC_EX_NORMAL_HIT | PROC_EX_INTERRUPT));
    for (uint32 procEx : { uint32(PROC_EX_NONE), uint32(PROC_EX_NORMAL_HIT), uint32(PROC_EX_CRITICAL_HIT),
                           uint32(PROC_EX_CAST_END), uint32(PROC_EX_MISS), uint32(PROC_EX_RESIST),
                           uint32(PROC_EX_IMMUNE) })
    {
        CHECK(!SpellMgr::InterruptedACast(procEx));
    }

    // A hit of Counterspell (2139) that interrupted a cast gives the buff.
    CHECK(Mage::InvocationGrants(2139, PROC_EX_NORMAL_HIT | PROC_EX_INTERRUPT));

    // Its hit on a target that casts nothing, its miss, its resist, its immunity and the end of its cast do not.
    for (uint32 procEx : { uint32(PROC_EX_NORMAL_HIT), uint32(PROC_EX_MISS), uint32(PROC_EX_RESIST),
                           uint32(PROC_EX_IMMUNE), uint32(PROC_EX_CAST_END), uint32(PROC_EX_NONE) })
    {
        CHECK(!Mage::InvocationGrants(2139, procEx));
    }

    // Nor does a hit of any other spell, an interrupt of another class among them (Pummel, 6552; Kick, 1766; Wind
    // Shear, 57994), or an event with no spell.
    for (uint32 spellId : { 133u, 30451u, 118u, 6552u, 1766u, 57994u, 0u })
    {
        CHECK(!Mage::InvocationGrants(spellId, PROC_EX_NORMAL_HIT | PROC_EX_INTERRUPT));
        CHECK(!Mage::InvocationGrants(spellId, PROC_EX_NORMAL_HIT));
    }
}

TEST(MageScripts_InvocationAcceptsACounterspellThatInterruptedACastAndDropsEveryOtherEvent)
{
    // The rows: the two ranks at the check-proc hook, one body, not Arcane Blast's buff's, the same in the game's
    // table; no proc script on the ranks or on the buff (87098), and no check-proc script on the buff.
    SpellHandlerRegistry registry;
    RegisterMageScripts(registry);
    CheckRowsInTheGame<CheckProcHook>(registry, INVOCATION_IDS);
    SpellHandler<CheckProcHook>::Function const invocation = registry.Find<CheckProcHook>(84723);
    CHECK(registry.Find<CheckProcHook>(84722) == invocation);
    CHECK(invocation != registry.Find<CheckProcHook>(36032));
    for (uint32 spellId : { 84722u, 84723u, 87098u })
    {
        CHECK(registry.Find<OnProcHook>(spellId) == NULL);
    }
    CHECK(registry.Find<CheckProcHook>(87098) == NULL);

    // Both ranks answer true for a Counterspell hit that interrupted a cast, so the engine's proc goes on though the
    // hit dealt no damage, and false for every other event: a Counterspell hit on a target that casts nothing, the end
    // of its cast, its miss, a Fireball hit with or without the interrupt mark, and an event with no spell.
    BareCreature mage;
    BareCreature camel;
    HolderStorage storage;
    SpellAuraHolder& holder = EmptyHolder(storage);
    SpellRowStorage rankRow;
    SpellRowStorage counterspellRow;
    SpellRowStorage fireballRow;
    SpellEntry const& counterspell = SpellRow(counterspellRow, 2139);
    SpellEntry const& fireball = SpellRow(fireballRow, 133);
    struct Event
    {
        SpellEntry const* spell;
        uint32 procEx;
        bool accepted;
    };
    Event const events[] =
    {
        { &counterspell, PROC_EX_NORMAL_HIT | PROC_EX_INTERRUPT, true },
        { &counterspell, PROC_EX_NORMAL_HIT, false },
        { &counterspell, PROC_EX_CAST_END, false },
        { &counterspell, PROC_EX_MISS, false },
        { &fireball, PROC_EX_NORMAL_HIT, false },
        { &fireball, PROC_EX_NORMAL_HIT | PROC_EX_INTERRUPT, false },
        { NULL, PROC_EX_NORMAL_HIT | PROC_EX_INTERRUPT, false },
    };
    for (uint32 rank : INVOCATION_IDS)
    {
        for (Event const& event : events)
        {
            CheckProcContext ctx(mage, &camel, SpellRow(rankRow, rank), AuraHandle(holder), event.spell, 0x10000,
                                 event.procEx, 0);
            SpellHandlerOutcome<bool> const outcome = registry.Dispatch<CheckProcHook>(rank, ctx);
            CHECK(outcome.IsReturn());
            CHECK_EQ(outcome.GetValue(), event.accepted);
        }
    }
}
