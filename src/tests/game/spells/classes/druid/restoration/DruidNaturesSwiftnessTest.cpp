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

#include "support/TestHarness.h"
#include "spells/classes/druid/restoration/NaturesSwiftness.h"
#include "data/dbc/DBCStores.h"
#include "data/dbc/DBCStructure.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/hooks/CheckProcHook.h"
#include "support/SpellHandlerGolden.h"

#include <utility>

/**
 * @file DruidNaturesSwiftnessTest.cpp
 * @brief Nature's Swiftness (spells/classes/druid/restoration/NaturesSwiftness.cpp): what spends the charge and the row.
 */

namespace
{
    /// Test-only SpellClassOptions.dbc rows.
    uint32 const DRUID_OPTIONS = 9450001;
    uint32 const OTHER_OPTIONS = 9450002;

    /// A Spell.dbc row with its id and its class options (SpellEntry has no default constructor).
    struct SpellRow
    {
        alignas(SpellEntry) unsigned char bytes[sizeof(SpellEntry)];

        SpellRow(uint32 id, uint32 classOptions) : bytes()
        {
            SpellEntry* row = reinterpret_cast<SpellEntry*>(bytes);
            row->ID = id;
            row->ClassOptionsID = classOptions;
        }

        SpellEntry const* Get() const
        {
            return reinterpret_cast<SpellEntry const*>(bytes);
        }
    };

    void AddClassOptions()
    {
        static SpellClassOptionsEntry druid;
        static SpellClassOptionsEntry other;
        druid.SpellClassSet = SPELLFAMILY_DRUID;
        other.SpellClassSet = SPELLFAMILY_POTION;
        sSpellClassOptionsStore.SetEntry(DRUID_OPTIONS, &druid);
        sSpellClassOptionsStore.SetEntry(OTHER_OPTIONS, &other);
    }
}

TEST(DruidNaturesSwiftness_SpendsOnADruidSpellOnly)
{
    AddClassOptions();
    CHECK(Druid::NaturesSwiftnessSpends(SpellRow(5185, DRUID_OPTIONS).Get(), false));
    CHECK(Druid::NaturesSwiftnessSpends(SpellRow(5185, DRUID_OPTIONS).Get(), true));
    CHECK(Druid::NaturesSwiftnessSpends(SpellRow(339, DRUID_OPTIONS).Get(), false));
    CHECK(!Druid::NaturesSwiftnessSpends(SpellRow(339, DRUID_OPTIONS).Get(), true));
    // Nature's Grasp's roots
    CHECK(!Druid::NaturesSwiftnessSpends(SpellRow(19975, DRUID_OPTIONS).Get(), false));
    CHECK(!Druid::NaturesSwiftnessSpends(SpellRow(78989, OTHER_OPTIONS).Get(), false));
    CHECK(!Druid::NaturesSwiftnessSpends(SpellRow(91019, 0).Get(), false));
    CHECK(!Druid::NaturesSwiftnessSpends(NULL, false));
}

TEST(DruidNaturesSwiftness_RegistersItsRows)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Druid::RegisterNaturesSwiftness(registry), uint32(1));
    CHECK_EQ(registry.Count(), std::size_t(1));

    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(registry.Find<CheckProcHook>(17116) != NULL);
    CHECK(game.Find<CheckProcHook>(17116) != NULL);
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(CheckProcHook::Key), uint32(17116))));
}
