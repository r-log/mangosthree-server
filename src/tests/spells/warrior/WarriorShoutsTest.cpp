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

/// Tests of the rule the warrior's shouts gave up (WR10): the classifier's arm that named Battle Shout and Commanding Shout
/// (spells of the warrior family whose class mask holds the shouts' bits) a positive shout, so that a warrior's second shout
/// took his first off a unit. The two spells, stored as the client's data holds them, are now normal spells: no specific, and no
/// per-caster stacking rule for them. Scenario 1858 records both shouts standing on the warrior and his friend, and the master's
/// replacement.

#include "support/TestHarness.h"
#include "spells/data/SpellMgr.h"
#include "data/stores/ServerSpellStore.h"
#include "data/dbc/DBCStores.h"
#include "data/dbc/DBCStructure.h"

namespace
{
    uint32 const BATTLE_SHOUT = 6673;
    uint32 const COMMANDING_SHOUT = 469;
    uint32 const OPTIONS_BATTLE = 94610;
    uint32 const OPTIONS_COMMANDING = 94611;

    SpellClassOptionsEntry s_optionsBattle;
    SpellClassOptionsEntry s_optionsCommanding;
    ServerSpell s_battle;
    ServerSpell s_commanding;

    // The two shouts put in the spell store as the client's data holds their class options: the warrior family and the mask
    // bits of each (word 0 bit 16 for Battle Shout, word 1 bit 7 for Commanding Shout).
    void StoreShouts()
    {
        s_optionsBattle.SpellClassSet = 4;
        s_optionsBattle.SpellClassMask = ClassFamilyMask(uint64(0x10000), 0);
        sSpellClassOptionsStore.SetEntry(OPTIONS_BATTLE, &s_optionsBattle);
        s_optionsCommanding.SpellClassSet = 4;
        s_optionsCommanding.SpellClassMask = ClassFamilyMask(uint64(0x8000000000), 0);
        sSpellClassOptionsStore.SetEntry(OPTIONS_COMMANDING, &s_optionsCommanding);
        SpellEntry& battle = s_battle.Entry();
        battle.ID = BATTLE_SHOUT;
        battle.ClassOptionsID = OPTIONS_BATTLE;
        sSpellStore.SetEntry(BATTLE_SHOUT, &battle);
        SpellEntry& commanding = s_commanding.Entry();
        commanding.ID = COMMANDING_SHOUT;
        commanding.ClassOptionsID = OPTIONS_COMMANDING;
        sSpellStore.SetEntry(COMMANDING_SHOUT, &commanding);
    }

    // Takes the two shouts out of the spell store again.
    void ForgetShouts()
    {
        sSpellStore.SetEntry(BATTLE_SHOUT, NULL);
        sSpellStore.SetEntry(COMMANDING_SHOUT, NULL);
    }
}

TEST(WarriorShouts_BattleShoutAndCommandingShoutAreNormalSpells)
{
    StoreShouts();
    CHECK_EQ(int(GetSpellSpecific(BATTLE_SHOUT)), int(SPELL_NORMAL));
    CHECK_EQ(int(GetSpellSpecific(COMMANDING_SHOUT)), int(SPELL_NORMAL));
    ForgetShouts();
}

TEST(WarriorShouts_NoSpellSpecificOfTheTwoStopsOneShoutFromStandingBesideTheOther)
{
    StoreShouts();
    SpellSpecific const battle = GetSpellSpecific(BATTLE_SHOUT);
    SpellSpecific const commanding = GetSpellSpecific(COMMANDING_SHOUT);
    // The per-caster rule answers for a specific, and none of the shouts holds one: not for a warrior's own two, not for the
    // same shout cast twice (a spell's own recast replaces its holder by its id, not by this rule).
    CHECK(!IsSingleFromSpellSpecificPerTargetPerCaster(battle, commanding));
    CHECK(!IsSingleFromSpellSpecificPerTargetPerCaster(commanding, battle));
    CHECK(!IsSingleFromSpellSpecificPerTargetPerCaster(battle, battle));
    CHECK(!IsSingleFromSpellSpecificSpellRanksPerTarget(battle, commanding));
    CHECK(!IsSingleFromSpellSpecificPerTarget(battle, commanding));
    ForgetShouts();
}

TEST(WarriorShouts_ThePositiveShoutSpecificStaysInTheEnumForTheOtherClasses)
{
    // The enumerator stays (its value is part of the table of specifics); only the warrior's use of it is gone.
    CHECK_EQ(int(SPELL_POSITIVE_SHOUT), 12);
    CHECK(!IsSingleFromSpellSpecificPerTargetPerCaster(SPELL_NORMAL, SPELL_NORMAL));
}
