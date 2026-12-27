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


/// Tests of rogue/combat/KillingSpree.cpp: its rows at 51690, what 61851 makes its holder immune to and that the two
/// stand together. Scenarios 2992 and 2993 read the damage and the freedom in game.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "data/dbc/SharedDefines.h"
#include "spells/classes/rogue/combat/KillingSpree.h"
#include "spells/data/tables/AuraRuleTables.h"
#include "spells/data/tables/StackingTables.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/AuraRemoveHook.h"
#include "spells/hooks/CheckCastHook.h"
#include "spells/hooks/PeriodicTickHook.h"

#include <cstddef>
#include <utility>

TEST(RogueKillingSpree_TheFileHoldsFourRowsInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Rogue::RegisterKillingSpree(registry), uint32(4));
    CHECK_EQ(registry.Count(), std::size_t(4));
    CHECK(registry.Find<CheckCastHook>(51690) != NULL);
    CHECK(registry.Find<AuraApplyHook>(51690) != NULL);
    CHECK(registry.Find<AuraRemoveHook>(51690) != NULL);
    CHECK(registry.Find<PeriodicTickHook>(51690) != NULL);
    for (uint32 key : { uint32(CheckCastHook::Key), uint32(AuraApplyHook::Key), uint32(AuraRemoveHook::Key),
                        uint32(PeriodicTickHook::Key) })
    {
        CHECK(SpellHandlerGolden::Holds(std::make_pair(key, uint32(51690))));
    }
}

TEST(RogueKillingSpree_TheBonusKeepsOffControlButNotDisarmOrSilence)
{
    uint32 const mask = Spells::ImmunityMaskOf(61851, 1733);
    for (uint32 mechanic : { uint32(MECHANIC_STUN), uint32(MECHANIC_FEAR), uint32(MECHANIC_ROOT),
                             uint32(MECHANIC_SNARE), uint32(MECHANIC_POLYMORPH) })
    {
        CHECK((mask & (1u << (mechanic - 1))) != 0);
    }
    CHECK_EQ(mask & (1u << (MECHANIC_DISARM - 1)), uint32(0));
    CHECK_EQ(mask & (1u << (MECHANIC_SILENCE - 1)), uint32(0));
}

TEST(RogueKillingSpree_TheSpreeAndItsBonusStandBesideTheirIconMates)
{
    CHECK(Spells::StandsBesideIconMates(51690));
    CHECK(Spells::StandsBesideIconMates(61851));
}
