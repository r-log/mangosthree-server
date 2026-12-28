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

/// Tests of the leaves of the warlock's Backdraft file (destruction/Backdraft.cpp).

#include "support/TestHarness.h"
#include "game/spells/classes/warlock/WarlockTestHelpers.h"

using namespace WarlockTests;

TEST(WarlockBackdraft_AnInstantShadowBoltTakesNoCharge)
{
    // A bare unit casts nothing, so the Shadow Bolt of the event had no cast time: each rank refuses it. Every other
    // event goes on to the engine's own tests.
    BareCreature warlock;
    HolderStorage storage;
    SpellRowStorage buffRow, boltRow, incinerateRow;
    SpellEntry const& bolt = SpellRow(boltRow, 686);
    SpellEntry const& incinerate = SpellRow(incinerateRow, 29722);
    for (uint32 buff : { 54274u, 54276u, 54277u })
    {
        SpellEntry const& spell = SpellRow(buffRow, buff);
        CheckProcContext instant(warlock, &warlock, spell, AuraHandle(EmptyHolder(storage)), &bolt, 0, 0, 0);
        SpellHandlerOutcome<bool> const refused = SpellHandlerRegistry::Game().Dispatch<CheckProcHook>(buff, instant);
        CHECK(refused.IsReturn());
        CHECK(refused.IsReturn() && !refused.GetValue());

        CheckProcContext other(warlock, &warlock, spell, AuraHandle(EmptyHolder(storage)), &incinerate, 0, 0, 0);
        CHECK(SpellHandlerRegistry::Game().Dispatch<CheckProcHook>(buff, other).IsContinue());
        CheckProcContext none(warlock, &warlock, spell, AuraHandle(EmptyHolder(storage)), NULL, 0, 0, 0);
        CHECK(SpellHandlerRegistry::Game().Dispatch<CheckProcHook>(buff, none).IsContinue());
    }
}
