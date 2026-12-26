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
#include "data/dbc/DBCStores.h"
#include "data/dbc/DBCStructure.h"
#include "data/dbc/SharedDefines.h"
#include "data/stores/ServerSpellStore.h"
#include "spells/data/SpellMgr.h"

/**
 * @file DruidDiminishingTest.cpp
 * @brief The diminishing returns of the druid's controls: Pounce, Maim and Bash are one kind of stun, its bleed none,
 * Cyclone its own group, and the slows and Faerie Fire's debuff limit a player's time alone.
 */

namespace
{
    struct Control
    {
        uint32 id;
        uint32 mechanic;        ///< the spell's, 0 for none
        uint64 familyMask;      ///< the client's class mask of the first two words
        DiminishingGroup group;
        int32 limitMs;          ///< on a player; 0 for no limit
    };
}

TEST(DruidDiminishing_EachControlIsInItsGroupWithItsLimit)
{
    Control const controls[] =
    {
        { 9005,  MECHANIC_STUN,  UI64LIT(0x00000020000), DIMINISHING_CONTROL_STUN, 8000 },
        { 9007,  MECHANIC_BLEED, UI64LIT(0x00000020000), DIMINISHING_NONE,         0 },
        { 22570, MECHANIC_STUN,  UI64LIT(0x08000000000), DIMINISHING_CONTROL_STUN, 8000 },
        { 5211,  MECHANIC_STUN,  0,                      DIMINISHING_CONTROL_STUN, 8000 },
        { 33786, MECHANIC_BANISH, UI64LIT(0x02000000000), DIMINISHING_CYCLONE,     8000 },
        { 88010, MECHANIC_BANISH, 0,                     DIMINISHING_CYCLONE,      8000 },
        { 58179, MECHANIC_SNARE, 0,                      DIMINISHING_LIMITONLY,    8000 },
        { 58180, MECHANIC_SNARE, 0,                      DIMINISHING_LIMITONLY,    8000 },
        { 91565, 0,              UI64LIT(0x00000000400), DIMINISHING_LIMITONLY,    40000 },
        { 770,   0,              UI64LIT(0x00000000400), DIMINISHING_NONE,         0 },
    };
    size_t const count = sizeof(controls) / sizeof(controls[0]);
    uint32 const kFirstRow = 95160;
    static ServerSpell spells[count];
    static SpellCategoriesEntry categories[count];
    static SpellClassOptionsEntry options[count];
    SpellEntry const* held[count];

    for (size_t i = 0; i < count; ++i)
    {
        Control const& control = controls[i];
        uint32 const row = kFirstRow + uint32(i);
        categories[i] = SpellCategoriesEntry();
        categories[i].Mechanic = control.mechanic;
        sSpellCategoriesStore.SetEntry(row, &categories[i]);
        options[i] = SpellClassOptionsEntry();
        options[i].SpellClassSet = SPELLFAMILY_DRUID;
        options[i].SpellClassMask = ClassFamilyMask(control.familyMask);
        sSpellClassOptionsStore.SetEntry(row, &options[i]);

        held[i] = sSpellStore.LookupEntry(control.id);
        SpellEntry& spell = spells[i].Entry();
        spell.ID = control.id;
        spell.CategoriesID = row;
        spell.ClassOptionsID = row;
        sSpellStore.SetEntry(control.id, &spell);
    }

    for (size_t i = 0; i < count; ++i)
    {
        SpellEntry const* spell = sSpellStore.LookupEntry(controls[i].id);
        DiminishingGroup const group = GetDiminishingReturnsGroupForSpell(spell, false);
        CHECK_EQ(int(group), int(controls[i].group));
        CHECK_EQ(GetDiminishingReturnsLimitDuration(group, spell), controls[i].limitMs);
    }

    for (size_t i = 0; i < count; ++i)
    {
        sSpellStore.SetEntry(controls[i].id, const_cast<SpellEntry*>(held[i]));
        sSpellCategoriesStore.SetEntry(kFirstRow + uint32(i), NULL);
        sSpellClassOptionsStore.SetEntry(kFirstRow + uint32(i), NULL);
    }
}
