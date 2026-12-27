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
#include "spells/data/tables/AuraRuleTables.h"
#include "spells/data/tables/StackingTables.h"

#include <cstddef>

/**
 * @file RogueStackingTest.cpp
 * @brief What of the rogue's stands beside what, with the client's icons and effects, and the diminishing returns of
 * his controls.
 */

namespace
{
    struct Effect
    {
        uint32 effect;          ///< 0 for none at this index
        uint32 aura;
        int32 misc;
        uint32 mechanic;
    };

    struct Spell
    {
        uint32 id;
        uint32 icon;
        uint32 family;          ///< 0 for no class options
        bool passive;
        Effect effects[MAX_EFFECT_INDEX];
    };

    uint32 const ROGUE = SPELLFAMILY_ROGUE;

    // the client's 4.3.4 rows of the auras the stacking rule is asked about
    Spell const SPELLS[] =
    {
        { 703,   498,  ROGUE, false, { { 6, 3, 0, 15 }, { 80, 0, 0, 0 }, { 64, 0, 0, 0 } } },
        { 1330,  498,  ROGUE, false, { { 6, 27, 0, 9 } } },
        { 1943,  500,  ROGUE, false, { { 6, 3, 0, 15 } } },
        { 2818,  513,  ROGUE, false, { { 6, 3, 0, 0 } } },
        { 2983,  516,  ROGUE, false, { { 6, 31, 0, 0 } } },
        { 13877, 1477, ROGUE, false, { { 6, 110, 3, 0 } } },
        { 16511, 153,  ROGUE, false, { { 121, 0, 0, 0 }, { 31, 0, 0, 0 }, { 6, 255, 15, 0 } } },
        { 31665, 2114, ROGUE, false, { { 6, 79, 127, 0 } } },
        { 31666, 2114, ROGUE, false, { { 6, 226, 0, 0 } } },
        { 57933, 3413, ROGUE, false, { { 6, 79, 127, 0 } } },
        { 57934, 3413, ROGUE, false, { { 130, 0, 30000, 0 }, { 6, 4, 0, 0 } } },
        { 58426, 2285, 0,     true,  { { 6, 4, 0, 0 } } },
        { 58427, 2285, ROGUE, false, { { 6, 110, 3, 0 } } },
        { 59628, 3413, ROGUE, false, { { 6, 4, 127, 0 } } },
        { 61922, 516,  ROGUE, false, { { 6, 104, 0, 0 } } },
        { 74002, 2114, 0,     false, { { 6, 87, 127, 0 } } },
        { 76577, 4884, ROGUE, false, { { 27, 4, 0, 0 }, { 6, 226, 0, 0 } } },
        { 88611, 4884, 0,     false, { { 6, 322, 0, 0 } } },
        { 89775, 153,  ROGUE, false, { { 6, 3, 0, 15 } } },
    };
    std::size_t const COUNT = sizeof(SPELLS) / sizeof(SPELLS[0]);

    ServerSpell s_rows[COUNT];
    SpellEffectEntry s_effects[COUNT][MAX_EFFECT_INDEX];
    SpellClassOptionsEntry s_options;
    uint32 const OPTIONS_ROW = 95190;
}

TEST(RogueStacking_TheRoguesAurasStandTogetherInBothOrders)
{
    s_options = SpellClassOptionsEntry();
    s_options.SpellClassSet = SPELLFAMILY_ROGUE;
    sSpellClassOptionsStore.SetEntry(OPTIONS_ROW, &s_options);

    SpellEntry const* held[COUNT];
    for (std::size_t i = 0; i < COUNT; ++i)
    {
        Spell const& spell = SPELLS[i];
        held[i] = sSpellStore.LookupEntry(spell.id);
        SpellEntry& row = s_rows[i].Entry();
        row.ID = spell.id;
        row.SpellIconID = spell.icon;
        row.ClassOptionsID = spell.family ? OPTIONS_ROW : 0;
        row.Attributes = spell.passive ? uint32(SPELL_ATTR_PASSIVE) : 0;
        sSpellStore.SetEntry(spell.id, &row);
        for (uint32 e = 0; e < MAX_EFFECT_INDEX; ++e)
        {
            if (!spell.effects[e].effect)
            {
                continue;
            }
            SpellEffectEntry& effect = s_effects[i][e];
            effect = SpellEffectEntry();
            effect.SpellID = spell.id;
            effect.EffectIndex = e;
            effect.Effect = spell.effects[e].effect;
            effect.EffectAura = spell.effects[e].aura;
            effect.EffectMiscValue_0 = spell.effects[e].misc;
            effect.EffectMechanic = spell.effects[e].mechanic;
            AddSpellEffectEntry(&effect);
        }
    }

    uint32 const pairs[][2] =
    {
        { 1943, 2818 },     // Rupture and Deadly Poison
        { 1943, 89775 },    // Rupture and the glyph's bleed
        { 2818, 89775 },    // Deadly Poison and the glyph's bleed
        { 16511, 89775 },   // Hemorrhage's debuff and its bleed
        { 57933, 59628 },   // Tricks' friend buff and the rogue's own running Tricks
        { 57933, 57934 },   // and his waiting one
        { 57933, 31665 },   // and Master of Subtlety
        { 57933, 31666 },
        { 31665, 74002 },   // Master of Subtlety and Combat Insight
        { 31666, 74002 },
        { 31665, 31666 },
        { 58427, 58426 },   // Overkill and its passive
        { 58427, 13877 },   // Overkill and Blade Flurry
        { 2983, 61922 },    // Sprint and Sprint on water
        { 76577, 88611 },   // Smoke Bomb's cast and aura
    };
    for (auto const& pair : pairs)
    {
        CHECK(!sSpellMgr.IsNoStackSpellDueToSpell(pair[0], pair[1]));
        CHECK(!sSpellMgr.IsNoStackSpellDueToSpell(pair[1], pair[0]));
    }

    // Garrote and its silence are one icon and no row: the silence is triggered by Garrote, and the pass over a unit's
    // auras lets a triggering and a triggered aura be
    CHECK(sSpellMgr.IsNoStackSpellDueToSpell(703, 1330));
    CHECK(sSpellMgr.IsNoStackSpellDueToSpell(1330, 703));
    // two of an icon that no row names still part
    CHECK(sSpellMgr.IsNoStackSpellDueToSpell(57934, 59628));
    CHECK(sSpellMgr.IsNoStackSpellDueToSpell(59628, 57934));

    for (std::size_t i = 0; i < COUNT; ++i)
    {
        sSpellStore.SetEntry(SPELLS[i].id, const_cast<SpellEntry*>(held[i]));
    }
    sSpellClassOptionsStore.SetEntry(OPTIONS_ROW, NULL);
}

TEST(RogueStacking_TheNewRowsStandBesideEveryOtherAuraOfTheirIcon)
{
    for (uint32 spell : { 1943u, 31665u, 31666u, 57933u, 58427u, 61922u, 88611u, 89775u })
    {
        CHECK(Spells::StandsBesideIconMates(spell));
    }
    for (uint32 spell : { 703u, 1330u, 2818u, 16511u, 57934u, 59628u })
    {
        CHECK(!Spells::StandsBesideIconMates(spell));
    }
}

TEST(RogueStacking_EveryStunIsOneGroupAndBlindIsAFear)
{
    struct Control
    {
        uint32 id;
        uint32 family;
        uint32 mechanic;        ///< the spell's category's
        DiminishingGroup group;
        int32 limitMs;          ///< on a player; 0 for no limit
    };
    Control const controls[] =
    {
        { 1833,  SPELLFAMILY_ROGUE, MECHANIC_STUN,     DIMINISHING_CONTROL_STUN,      8000 },
        { 408,   SPELLFAMILY_ROGUE, MECHANIC_STUN,     DIMINISHING_CONTROL_STUN,      8000 },
        { 9005,  SPELLFAMILY_DRUID, MECHANIC_STUN,     DIMINISHING_CONTROL_STUN,      8000 },
        { 2094,  SPELLFAMILY_ROGUE, MECHANIC_DISORIENTED, DIMINISHING_FEAR_CHARM_BLIND, 8000 },
        { 3409,  SPELLFAMILY_ROGUE, MECHANIC_SNARE,    DIMINISHING_LIMITONLY,         8000 },
        { 44289, SPELLFAMILY_ROGUE, MECHANIC_SNARE,    DIMINISHING_LIMITONLY,         8000 },
        { 6770,  SPELLFAMILY_ROGUE, MECHANIC_SAPPED,   DIMINISHING_DISORIENT,         8000 },
        { 1776,  SPELLFAMILY_ROGUE, MECHANIC_KNOCKOUT, DIMINISHING_DISORIENT,         8000 },
    };
    size_t const count = sizeof(controls) / sizeof(controls[0]);
    uint32 const kFirstRow = 95200;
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
        options[i].SpellClassSet = control.family;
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

TEST(RogueStacking_EachRoguesVendettaStandsBesideAnothers)
{
    ServerSpell row;
    SpellEntry& spell = row.Entry();
    spell.ID = 79140;
    CHECK(Spells::StandsPerCaster(spell));
}
