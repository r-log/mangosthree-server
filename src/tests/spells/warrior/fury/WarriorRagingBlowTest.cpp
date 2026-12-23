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

/// Tests of what WR23 changed in the engine, the parts that need no world: that Raging Blow's two weapon hits (96103
/// and 85384) are the ids the no-avoidance table names, and the blow that casts them (85288) is not, so the blow rolls
/// miss, dodge and parry once and its hits roll none; and that Battle Shout and Rampage, stored as the 4.3.4 client
/// data holds them (Rampage a passive, Battle Shout not), stand together with the warrior's icon arm gone from
/// SpellMgr's stacking rule: by the rule that lets a passive stand beside a spell that is none and, were Rampage no
/// passive, by the generic rule over their effects; while a rival of Battle Shout's icon still replaces it. Scenarios
/// 1930 to 1932 record the hit rolls on the staged warrior and 1933 the two spells standing together.

#include "support/TestHarness.h"
#include "spells/data/SpellMgr.h"
#include "spells/data/tables/DamageTables.h"
#include "spells/data/tables/StackingTables.h"
#include "data/stores/ServerSpellStore.h"
#include "data/dbc/DBCStores.h"
#include "data/dbc/DBCStructure.h"
#include "data/dbc/SharedDefines.h"

namespace
{
    // The ids of Raging Blow's blow and its two hits (Spell.dbc, the 4.3.4 client data).
    uint32 const RAGING_BLOW = 85288;
    uint32 const RAGING_BLOW_MAIN_HAND = 96103;
    uint32 const RAGING_BLOW_OFF_HAND = 85384;

    // Battle Shout and Rampage as the data holds them: the warrior's family (class set 4), icons 456 and 2006, and the
    // attribute words 0x00050010 and 0x00000050 (Rampage holds the passive bit, 0x40). Rows the test stores under ids
    // no other test uses (the test binary loads no client data), so that no other test's spell is touched; the arm it
    // checks was by icon and family alone.
    uint32 const SHOUT_ROW = 94620;
    uint32 const RAMPAGE_ROW = 94621;
    uint32 const SHOUT_RIVAL_ROW = 94622;
    uint32 const OPTIONS_WARRIOR = 94623;
    uint32 const ACTIVE_RAMPAGE_ROW = 94624;
    uint32 const SHOUT_ICON = 456;
    uint32 const RAMPAGE_ICON = 2006;
    uint32 const WARRIOR_CLASS_SET = 4;
    uint32 const SHOUT_ATTRIBUTES = 0x00050010;
    uint32 const RAMPAGE_ATTRIBUTES = 0x00000050;
    uint32 const MOD_STAT_POINTS = 15;
    uint32 const RAID_CRIT_POINTS = 5;
    uint32 const SELF_CRIT_POINTS = 2;

    SpellClassOptionsEntry s_optionsWarrior;
    ServerSpell s_shout;
    ServerSpell s_rampage;
    ServerSpell s_activeRampage;
    ServerSpell s_shoutRival;
    SpellEffectEntry s_shoutEffects[3];
    SpellEffectEntry s_rampageEffects[2];
    SpellEffectEntry s_activeRampageEffects[2];
    SpellEffectEntry s_rivalEffects[3];

    // One effect of a stored spell: its place, kind, aura and points (0 for none), as the data holds them.
    SpellEffectEntry EffectRow(uint32 spellId, uint32 index, uint32 effect, uint32 aura, int32 points, uint32 trigger)
    {
        SpellEffectEntry row = SpellEffectEntry();
        row.SpellID = spellId;
        row.EffectIndex = index;
        row.Effect = effect;
        row.EffectAura = aura;
        row.EffectBasePoints = points;
        row.EffectTriggerSpell = trigger;
        return row;
    }

    // Battle Shout's three effects: Strength and Agility (aura 29, 15 each) and the trigger of its rage (92049).
    void ShoutEffects(SpellEffectEntry (&rows)[3], uint32 spellId)
    {
        rows[0] = EffectRow(spellId, 0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_MOD_STAT, MOD_STAT_POINTS, 0);
        rows[1] = EffectRow(spellId, 1, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_MOD_STAT, MOD_STAT_POINTS, 0);
        rows[2] = EffectRow(spellId, 2, SPELL_EFFECT_TRIGGER_SPELL, 0, 100, 92049);
        for (SpellEffectEntry const& row : rows)
        {
            AddSpellEffectEntry(&row);
        }
    }

    // Rampage's two effects: the raid's crit aura (the area effect 65 with aura 290, 5) and his own (aura 52, 2).
    void RampageEffects(SpellEffectEntry (&rows)[2], uint32 spellId)
    {
        rows[0] = EffectRow(spellId, 0, SPELL_EFFECT_APPLY_AREA_AURA_RAID, SPELL_AURA_MOD_ALL_CRIT_CHANCE,
                            RAID_CRIT_POINTS, 0);
        rows[1] = EffectRow(spellId, 1, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_MOD_CRIT_PERCENT, SELF_CRIT_POINTS, 0);
        for (SpellEffectEntry const& row : rows)
        {
            AddSpellEffectEntry(&row);
        }
    }

    // One stored spell: its id, icon and attribute word, under the warrior's class options.
    void StoreSpell(ServerSpell& stored, uint32 spellId, uint32 icon, uint32 attributes)
    {
        SpellEntry& row = stored.Entry();
        row.ID = spellId;
        row.SpellIconID = icon;
        row.Attributes = attributes;
        row.ClassOptionsID = OPTIONS_WARRIOR;
        sSpellStore.SetEntry(spellId, &row);
    }

    // Puts Battle Shout, Rampage (a passive), a Rampage that is no passive and a rival of Battle Shout's icon in the
    // spell store, with their class and effects.
    void StoreRows()
    {
        s_optionsWarrior.SpellClassSet = WARRIOR_CLASS_SET;
        sSpellClassOptionsStore.SetEntry(OPTIONS_WARRIOR, &s_optionsWarrior);

        ShoutEffects(s_shoutEffects, SHOUT_ROW);
        ShoutEffects(s_rivalEffects, SHOUT_RIVAL_ROW);
        RampageEffects(s_rampageEffects, RAMPAGE_ROW);
        RampageEffects(s_activeRampageEffects, ACTIVE_RAMPAGE_ROW);

        StoreSpell(s_shout, SHOUT_ROW, SHOUT_ICON, SHOUT_ATTRIBUTES);
        StoreSpell(s_rampage, RAMPAGE_ROW, RAMPAGE_ICON, RAMPAGE_ATTRIBUTES);
        StoreSpell(s_activeRampage, ACTIVE_RAMPAGE_ROW, RAMPAGE_ICON, SHOUT_ATTRIBUTES);
        StoreSpell(s_shoutRival, SHOUT_RIVAL_ROW, SHOUT_ICON, SHOUT_ATTRIBUTES);
    }

    // Takes the four rows and the class options out of the stores again.
    void ForgetRows()
    {
        sSpellStore.SetEntry(SHOUT_ROW, NULL);
        sSpellStore.SetEntry(RAMPAGE_ROW, NULL);
        sSpellStore.SetEntry(ACTIVE_RAMPAGE_ROW, NULL);
        sSpellStore.SetEntry(SHOUT_RIVAL_ROW, NULL);
        sSpellClassOptionsStore.SetEntry(OPTIONS_WARRIOR, NULL);
    }
}

TEST(WarriorRagingBlow_TheTwoHitsRollNoAvoidanceAndTheBlowThatCastsThemDoes)
{
    CHECK(Spells::RollsNoAvoidance(RAGING_BLOW_MAIN_HAND));
    CHECK(Spells::RollsNoAvoidance(RAGING_BLOW_OFF_HAND));
    CHECK(!Spells::RollsNoAvoidance(RAGING_BLOW));
}

TEST(WarriorRagingBlow_BattleShoutAndRampageStandTogetherWithTheIconArmGoneInEitherOrder)
{
    StoreRows();

    // Neither the warrior's table nor an icon arm names them. As the data holds them, Rampage is a passive and Battle
    // Shout is none, and a passive stands beside a spell that is not one
    CHECK(!Spells::WarriorSpellsStack(SHOUT_ROW, RAMPAGE_ROW));
    CHECK(!Spells::WarriorSpellsStack(RAMPAGE_ROW, SHOUT_ROW));
    CHECK(!sSpellMgr.IsNoStackSpellDueToSpell(SHOUT_ROW, RAMPAGE_ROW));
    CHECK(!sSpellMgr.IsNoStackSpellDueToSpell(RAMPAGE_ROW, SHOUT_ROW));

    // Were Rampage no passive, the generic rule answers "stack" too: the effects differ (Battle Shout's first effect
    // applies an aura, Rampage's is the raid's area aura), and the two icons differ
    CHECK(!sSpellMgr.IsNoStackSpellDueToSpell(SHOUT_ROW, ACTIVE_RAMPAGE_ROW));
    CHECK(!sSpellMgr.IsNoStackSpellDueToSpell(ACTIVE_RAMPAGE_ROW, SHOUT_ROW));

    // The control: another aura of Battle Shout's icon and shape is still a rival of the generic rule's, so the rule
    // that answered the pair is live
    CHECK(sSpellMgr.IsNoStackSpellDueToSpell(SHOUT_ROW, SHOUT_RIVAL_ROW));
    CHECK(sSpellMgr.IsNoStackSpellDueToSpell(SHOUT_RIVAL_ROW, SHOUT_ROW));

    ForgetRows();
    CHECK(sSpellStore.LookupEntry(SHOUT_ROW) == NULL);
}
