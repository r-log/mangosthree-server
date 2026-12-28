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

/// Tests of shared/Mixology.cpp: the flasks and elixirs that hold an amount row. Scenario 3295 records the amounts in
/// play (the drinker must be a player who knows the recipe).

#include "support/TestHarness.h"
#include "spells/classes/shared/Mixology.h"
#include "spells/hooks/AuraAmountHook.h"
#include "spells/handlers/SpellHandlerRegistry.h"

TEST(Mixology_EveryFlaskAndElixirWithAnExtraAmountHoldsOneRow)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Shared::RegisterMixology(registry), uint32(26));
    CHECK_EQ(registry.CountAt(AuraAmountHook::Key), std::size_t(26));
    // older flasks, then Cataclysm elixirs
    for (uint32 spellId : { 53760u, 53755u, 54212u, 28519u, 28520u, 17628u, 28521u, 28540u, 17627u, 79635u, 79631u,
                            79480u, 79474u, 79477u, 79632u, 79481u, 79468u })
    {
        CHECK(registry.Find<AuraAmountHook>(spellId) != NULL);
    }
    // Flask of Stoneblood: no source gives the alchemist's amount
    CHECK(registry.Find<AuraAmountHook>(53758) == NULL);
}
