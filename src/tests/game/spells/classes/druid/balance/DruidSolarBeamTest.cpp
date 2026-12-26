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
 * @file DruidSolarBeamTest.cpp
 * @brief Solar Beam (spells/classes/druid/balance/SolarBeam.cpp): its row, and its silence, which knows no
 * diminishing returns and stands beside the beam's own aura.
 */

#include "support/TestHarness.h"
#include "data/dbc/DBCStores.h"
#include "data/dbc/DBCStructure.h"
#include "data/dbc/SharedDefines.h"
#include "data/stores/ServerSpellStore.h"
#include "spells/classes/druid/balance/SolarBeam.h"
#include "spells/data/SpellMgr.h"
#include "spells/data/tables/AuraRuleTables.h"
#include "spells/data/tables/StackingTables.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/hooks/PeriodicTickHook.h"
#include "support/SpellHandlerGolden.h"

#include <utility>

TEST(DruidSolarBeam_TheFileHoldsItsRowInTheGameAndTheGolden)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Druid::RegisterSolarBeam(registry), uint32(1));
    CHECK_EQ(registry.Count(), std::size_t(1));

    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(registry.Find<PeriodicTickHook>(78675) != NULL);
    CHECK(game.Find<PeriodicTickHook>(78675) == registry.Find<PeriodicTickHook>(78675));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(PeriodicTickHook::Key), uint32(78675))));
}

TEST(DruidSolarBeam_TheSilenceStandsBesideTheBeamsAura)
{
    CHECK(Spells::StandsBesideIconMates(81261));
}

TEST(DruidSolarBeam_TheSilenceHasNoDiminishingReturnsAndAPlainSilenceKeepsItsGroup)
{
    CHECK(Spells::HasNoDiminishing(81261));
    CHECK(!Spells::HasNoDiminishing(15487));

    // Two silences by their mechanic alone: Solar Beam's and the priest's Silence.
    static SpellCategoriesEntry categories;
    categories = SpellCategoriesEntry();
    categories.Mechanic = MECHANIC_SILENCE;
    uint32 const kCategories = 95140;
    sSpellCategoriesStore.SetEntry(kCategories, &categories);

    uint32 const ids[] = { 81261, 15487 };
    static ServerSpell rows[2];
    SpellEntry const* held[2];
    for (int i = 0; i < 2; ++i)
    {
        held[i] = sSpellStore.LookupEntry(ids[i]);
        SpellEntry& row = rows[i].Entry();
        row.ID = ids[i];
        row.CategoriesID = kCategories;
        sSpellStore.SetEntry(ids[i], &row);
    }

    for (bool triggered : { false, true })
    {
        CHECK_EQ(int(GetDiminishingReturnsGroupForSpell(sSpellStore.LookupEntry(81261), triggered)),
                 int(DIMINISHING_NONE));
        CHECK_EQ(int(GetDiminishingReturnsGroupForSpell(sSpellStore.LookupEntry(15487), triggered)),
                 int(DIMINISHING_SILENCE));
    }

    for (int i = 0; i < 2; ++i)
    {
        sSpellStore.SetEntry(ids[i], const_cast<SpellEntry*>(held[i]));
    }
    sSpellCategoriesStore.SetEntry(kCategories, NULL);
}
