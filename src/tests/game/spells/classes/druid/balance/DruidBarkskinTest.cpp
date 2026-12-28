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

/**
 * @file DruidBarkskinTest.cpp
 * @brief Barkskin (spells/classes/druid/balance/Barkskin.cpp): its rows.
 */

#include "support/TestHarness.h"
#include "spells/classes/druid/balance/Barkskin.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/AuraRemoveHook.h"
#include "spells/hooks/CheckCastHook.h"
#include "game/spells/classes/shaman/ShamanTestHelpers.h"
#include "support/SpellHandlerGolden.h"

#include <utility>

TEST(DruidBarkskin_TheFileHoldsItsRowsInTheGameAndTheGolden)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Druid::RegisterBarkskin(registry), uint32(3));
    CHECK_EQ(registry.Count(), std::size_t(3));

    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(registry.Find<AuraApplyHook>(22812) != NULL);
    CHECK(game.Find<AuraApplyHook>(22812) == registry.Find<AuraApplyHook>(22812));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AuraApplyHook::Key), uint32(22812))));
    CHECK(registry.Find<AuraRemoveHook>(22812) != NULL);
    CHECK(game.Find<AuraRemoveHook>(22812) == registry.Find<AuraRemoveHook>(22812));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AuraRemoveHook::Key), uint32(22812))));
    CHECK(registry.Find<CheckCastHook>(22812) != NULL);
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(CheckCastHook::Key), uint32(22812))));
}

TEST(DruidBarkskin_AHexedDruidCannotCastIt)
{
    SpellHandlerRegistry registry;
    Druid::RegisterBarkskin(registry);
    ShamanTests::BareCreature druid;
    druid.Be(50249, 9);
    ShamanTests::SpellRowStorage row;
    SpellEntry const& barkskin = ShamanTests::SpellRow(row, 22812);
    CheckCastContext free(druid, &druid, barkskin, true);
    CHECK(registry.Dispatch<CheckCastHook>(22812, free).IsContinue());
    ShamanTests::HolderStorage storage;
    druid.HoldAura(51514, ShamanTests::EmptyHolder(storage));
    CheckCastContext hexed(druid, &druid, barkskin, true);
    SpellHandlerOutcome<SpellCastResult> const refused = registry.Dispatch<CheckCastHook>(22812, hexed);
    CHECK(refused.IsReturn());
    CHECK(refused.IsReturn() && refused.GetValue() == SPELL_FAILED_PACIFIED);
}
