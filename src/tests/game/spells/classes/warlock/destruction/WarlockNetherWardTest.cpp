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

/// Tests of the leaves of the warlock's nether ward (destruction/NetherWard.cpp).

#include "support/TestHarness.h"
#include "spells/hooks/AuraAmountHook.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/data/SpellMgr.h"
#include "data/dbc/SharedDefines.h"
#include "spells/classes/warlock/destruction/NetherProtection.h"
#include "spells/classes/warlock/destruction/NetherWard.h"
#include "game/spells/classes/warlock/WarlockTestHelpers.h"

using namespace WarlockTests;

TEST(WarlockHavocWards_TheArmorsOverrideNamesNetherWardWithTheTalentAndShadowWardWithout)
{
    CHECK_EQ(Warlock::WardOverride(true), int32(91711));
    CHECK_EQ(Warlock::WardOverride(false), int32(6229));
}

TEST(WarlockHavocWards_ThePerSchoolBuffIsThatOfTheFirstSchoolOfTheSpell)
{
    CHECK_EQ(Warlock::NetherProtectionBuff(SPELL_SCHOOL_MASK_HOLY), uint32(54370));
    CHECK_EQ(Warlock::NetherProtectionBuff(SPELL_SCHOOL_MASK_FIRE), uint32(54371));
    CHECK_EQ(Warlock::NetherProtectionBuff(SPELL_SCHOOL_MASK_FROST), uint32(54372));
    CHECK_EQ(Warlock::NetherProtectionBuff(SPELL_SCHOOL_MASK_ARCANE), uint32(54373));
    CHECK_EQ(Warlock::NetherProtectionBuff(SPELL_SCHOOL_MASK_SHADOW), uint32(54374));
    CHECK_EQ(Warlock::NetherProtectionBuff(SPELL_SCHOOL_MASK_NATURE), uint32(54375));

    // A physical first school and no school give none, a spell of several schools the buff of the lowest bit (Fire is
    // below Frost, Holy below all), as the engine's first-school rule picks it.
    CHECK_EQ(Warlock::NetherProtectionBuff(SPELL_SCHOOL_MASK_NORMAL), uint32(0));
    CHECK_EQ(Warlock::NetherProtectionBuff(SPELL_SCHOOL_MASK_NONE), uint32(0));
    CHECK_EQ(Warlock::NetherProtectionBuff(SPELL_SCHOOL_MASK_NORMAL | SPELL_SCHOOL_MASK_FIRE), uint32(0));
    CHECK_EQ(Warlock::NetherProtectionBuff(SPELL_SCHOOL_MASK_ALL), uint32(0));
    CHECK_EQ(Warlock::NetherProtectionBuff(SPELL_SCHOOL_MASK_FIRE | SPELL_SCHOOL_MASK_FROST), uint32(54371));
    CHECK_EQ(Warlock::NetherProtectionBuff(SPELL_SCHOOL_MASK_MAGIC), uint32(54370));
    CHECK_EQ(Warlock::NetherProtectionBuff(SPELL_SCHOOL_MASK_SHADOW | SPELL_SCHOOL_MASK_ARCANE), uint32(54374));

    // Any absorbed part gives the buff its chance; none gives none.
    CHECK(Warlock::NetherProtectionTakes(1));
    CHECK(Warlock::NetherProtectionTakes(5000));
    CHECK(!Warlock::NetherProtectionTakes(0));
}

TEST(WarlockHavocWards_TheArmorsOverrideAmountFollowsTheTalentTheirHolderHolds)
{
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    SpellRowStorage row;
    BareCreature warlock;
    for (uint32 armor : { DEMON_ARMOR, FEL_ARMOR })
    {
        // The third effect, the override of Shadow Ward: the data's 6112, which names no spell, becomes Shadow Ward for a
        // warlock without the talent. The armor's other effects keep their amounts.
        int32 amount = 6112;
        AuraAmountContext third(&warlock, warlock, SpellRowOfSchool(row, armor), EFFECT_INDEX_2, amount);
        CHECK(game.Dispatch<AuraAmountHook>(armor, third).IsContinue());
        CHECK_EQ(amount, int32(6229));
        for (SpellEffectIndex index : { EFFECT_INDEX_0, EFFECT_INDEX_1 })
        {
            amount = 90;
            AuraAmountContext other(&warlock, warlock, SpellRowOfSchool(row, armor), index, amount);
            CHECK(game.Dispatch<AuraAmountHook>(armor, other).IsContinue());
            CHECK_EQ(amount, int32(90));
        }
    }

    // With the talent it is Nether Ward's absorb, whoever cast the aura (the unit the aura is made for holds the talent).
    HolderStorage storage;
    warlock.HoldAura(NETHER_WARD_TALENT, EmptyHolder(storage));
    for (uint32 armor : { DEMON_ARMOR, FEL_ARMOR })
    {
        int32 amount = 6112;
        AuraAmountContext talented(&warlock, warlock, SpellRowOfSchool(row, armor), EFFECT_INDEX_2, amount);
        game.Dispatch<AuraAmountHook>(armor, talented);
        CHECK_EQ(amount, int32(91711));

        amount = 6112;
        AuraAmountContext noCaster(NULL, warlock, SpellRowOfSchool(row, armor), EFFECT_INDEX_2, amount);
        game.Dispatch<AuraAmountHook>(armor, noCaster);
        CHECK_EQ(amount, int32(91711));
    }
}
