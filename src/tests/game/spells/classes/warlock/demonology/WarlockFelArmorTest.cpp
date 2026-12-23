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

/// Tests of the leaves of the warlock's fel armor (demonology/FelArmor.cpp).

#include "support/TestHarness.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/AuraRemoveHook.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/auras/SpellAuras.h"
#include "entities/creature/Creature.h"
#include "data/dbc/DBCStores.h"
#include "data/dbc/DBCStructure.h"
#include "spells/data/SpellMgr.h"
#include "spells/SpellCooldownMgr.h"
#include "spells/classes/warlock/affliction/DarkIntent.h"
#include "spells/classes/warlock/demonology/FelArmor.h"
#include "ai/CreatureAI.h"
#include "data/dbc/SharedDefines.h"
#include "spells/handlers/SpellEffectScriptHandlers.h"
#include "game/spells/classes/warlock/WarlockTestHelpers.h"

#include <cstddef>

using namespace WarlockTests;

namespace
{
    uint32 const FEL_ARMOR_HEAL = 96379;

    uint32 const DARK_INTENT = 80398;

    uint32 const RAIN_OF_FIRE_HIT = 3000003;

    uint32 const RAIN_OF_FIRE_FEL_ARMOR_DARK_INTENT = 3000004;

    // The first effect of a spell, aimed at `first` and `second`, in the spell effect table.
    void StoreSchoolDamageEffect(SpellEffectEntry& effect, uint32 spellId, uint32 first, uint32 second)
    {
        effect = SpellEffectEntry();
        effect.SpellID = spellId;
        effect.EffectIndex = EFFECT_INDEX_0;
        effect.Effect = SPELL_EFFECT_SCHOOL_DAMAGE;
        effect.ImplicitTarget_0 = first;
        effect.ImplicitTarget_1 = second;
        AddSpellEffectEntry(&effect);
    }

    // The targets of the spells the tests judge, as the client's data holds them: Shadow Bolt and Corruption at the
    // chain damage target (6), Rain of Fire's hit at the dynamic object's enemies (76) and the enemies in the area
    // (16).
    void StoreTargets()
    {
        static SpellEffectEntry bolt, corruption, rain;
        static bool stored = false;
        if (stored)
        {
            return;
        }
        stored = true;
        StoreSchoolDamageEffect(bolt, SHADOW_BOLT_FEL_ARMOR_DARK_INTENT, TARGET_CHAIN_DAMAGE, 0);
        StoreSchoolDamageEffect(corruption, CORRUPTION_FEL_ARMOR_DARK_INTENT, TARGET_CHAIN_DAMAGE, 0);
        StoreSchoolDamageEffect(rain, RAIN_OF_FIRE_HIT, 76, TARGET_ALL_ENEMY_IN_AREA_INSTANT);
    }
}

TEST(WarlockFelArmorDarkIntent_TheFilesHoldTheirNineRowsInTheGame)
{
    // Fel Armor: the check-proc and on-proc rows of 28176; Dark Intent: the aura-apply row of 85767, the aura-remove,
    // check-proc and on-proc rows of 85767 and of 85768 (seven). No default.
    SpellHandlerRegistry registry;
    CHECK_EQ(Warlock::RegisterFelArmor(registry), uint32(2));
    CHECK_EQ(Warlock::RegisterDarkIntent(registry), uint32(7));
    CHECK_EQ(registry.Count(), std::size_t(9));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(AuraApplyHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(AuraRemoveHook::Key), std::size_t(2));
    CHECK_EQ(registry.CountAt(CheckProcHook::Key), std::size_t(3));
    CHECK_EQ(registry.CountAt(OnProcHook::Key), std::size_t(3));

    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    for (uint32 spellId : { FEL_ARMOR, TARGET_LINK, WARLOCK_LINK })
    {
        CHECK(registry.Find<CheckProcHook>(spellId) != NULL);
        CHECK(game.Find<CheckProcHook>(spellId) == registry.Find<CheckProcHook>(spellId));
        CHECK(registry.Find<OnProcHook>(spellId) != NULL);
        CHECK(game.Find<OnProcHook>(spellId) == registry.Find<OnProcHook>(spellId));
    }
    for (uint32 spellId : { TARGET_LINK, WARLOCK_LINK })
    {
        CHECK(registry.Find<AuraRemoveHook>(spellId) != NULL);
        CHECK(game.Find<AuraRemoveHook>(spellId) == registry.Find<AuraRemoveHook>(spellId));
    }
    CHECK(registry.Find<AuraApplyHook>(TARGET_LINK) != NULL);
    CHECK(game.Find<AuraApplyHook>(TARGET_LINK) == registry.Find<AuraApplyHook>(TARGET_LINK));
    // The two links share the check-proc body and have a body each for the proc and the removal.
    CHECK(registry.Find<CheckProcHook>(TARGET_LINK) == registry.Find<CheckProcHook>(WARLOCK_LINK));
    CHECK(registry.Find<OnProcHook>(TARGET_LINK) != registry.Find<OnProcHook>(WARLOCK_LINK));
    CHECK(registry.Find<AuraRemoveHook>(TARGET_LINK) != registry.Find<AuraRemoveHook>(WARLOCK_LINK));

    // The heal, the cast and the variants hold no row of these files; 85768 holds no apply row.
    for (uint32 spellId : { FEL_ARMOR_HEAL, DARK_INTENT, uint32(94310), uint32(85759) })
    {
        CHECK(registry.Find<CheckProcHook>(spellId) == NULL);
        CHECK(registry.Find<OnProcHook>(spellId) == NULL);
        CHECK(registry.Find<AuraApplyHook>(spellId) == NULL);
        CHECK(registry.Find<AuraRemoveHook>(spellId) == NULL);
    }
    CHECK(registry.Find<AuraApplyHook>(WARLOCK_LINK) == NULL);
    CHECK(registry.Find<AuraRemoveHook>(FEL_ARMOR) == NULL);
}

TEST(WarlockFelArmorDarkIntent_FelArmorTakesTheDamageOfASingleTargetHitOrTick)
{
    // A hit and a tick that dealt damage, normal or critical: taken.
    CHECK(Warlock::FelArmorTakes(true, false, HIT, NORMAL, 1000));
    CHECK(Warlock::FelArmorTakes(true, false, HIT, CRIT, 1000));
    CHECK(Warlock::FelArmorTakes(true, false, TICK, NORMAL, 300));
    CHECK(Warlock::FelArmorTakes(true, false, TICK, CRIT, 300));
    CHECK(Warlock::FelArmorTakes(true, false, HIT, NORMAL, 1));

    // An area spell's hit or tick (Rain of Fire's, Hellfire's), an event with no spell (a swing), damage of 0 (an
    // absorbed hit, the cast's end), a heal over time's tick and an event that did not land: refused.
    CHECK(!Warlock::FelArmorTakes(true, true, HIT, NORMAL, 1000));
    CHECK(!Warlock::FelArmorTakes(true, true, TICK, NORMAL, 300));
    CHECK(!Warlock::FelArmorTakes(false, false, SWING, NORMAL, 1000));
    CHECK(!Warlock::FelArmorTakes(false, false, HIT, NORMAL, 1000));
    CHECK(!Warlock::FelArmorTakes(true, false, HIT, NORMAL, 0));
    CHECK(!Warlock::FelArmorTakes(true, false, TICK, NORMAL, 0));
    CHECK(!Warlock::FelArmorTakes(true, false, TICK, NORMAL | HEAL_TICK, 300));
    CHECK(!Warlock::FelArmorTakes(true, false, TICK, CRIT | HEAL_TICK, 300));
    CHECK(!Warlock::FelArmorTakes(true, false, HIT, PROC_EX_CAST_END, 1000));
    CHECK(!Warlock::FelArmorTakes(true, false, HIT, PROC_EX_RESIST, 1000));
    CHECK(!Warlock::FelArmorTakes(true, false, HIT, PROC_EX_NONE, 1000));

    // Another flag of the event: a swing, a helpful hit, a tick he takes: refused.
    CHECK(!Warlock::FelArmorTakes(true, false, SWING, NORMAL, 1000));
    CHECK(!Warlock::FelArmorTakes(true, false, HELP, NORMAL, 1000));
    CHECK(!Warlock::FelArmorTakes(true, false, TAKEN_TICK, NORMAL, 300));
}

TEST(WarlockFelArmorDarkIntent_FelArmorHealsItsPercentOfTheDamageWithTheFractionCutOff)
{
    // The aura's dummy value is 3: 3 percent of the damage, the fraction cut off.
    CHECK_EQ(Warlock::FelArmorHeal(3, 1000), 30);
    CHECK_EQ(Warlock::FelArmorHeal(3, 999), 29);
    CHECK_EQ(Warlock::FelArmorHeal(3, 34), 1);
    CHECK_EQ(Warlock::FelArmorHeal(3, 33), 0);
    CHECK_EQ(Warlock::FelArmorHeal(3, 0), 0);
    CHECK_EQ(Warlock::FelArmorHeal(3, 12345), 370);
    // Demonic Aegis raises the dummy value: the same rule for any percent.
    CHECK_EQ(Warlock::FelArmorHeal(6, 1000), 60);
    CHECK_EQ(Warlock::FelArmorHeal(100, 777), 777);
    // No percent, a negative percent: nothing; a huge product keeps its value in 64 bits and is held to the points'
    // limit.
    CHECK_EQ(Warlock::FelArmorHeal(0, 1000), 0);
    CHECK_EQ(Warlock::FelArmorHeal(-3, 1000), 0);
    CHECK_EQ(Warlock::FelArmorHeal(3, 4000000000u), 120000000);
    CHECK_EQ(Warlock::FelArmorHeal(1000, 4000000000u), 2147483647);
}

TEST(WarlockFelArmorDarkIntent_FelArmorsRowsGateOnTheSpellsTargetsAndTheEffect)
{
    StoreTargets();
    BareCreatureLeavingAuras warlock;
    SpellRowStorage boltRow, corruptionRow, rainHitRow, rainRow;
    SpellEntry const& bolt = SpellRow(boltRow, SHADOW_BOLT_FEL_ARMOR_DARK_INTENT);
    SpellEntry const& corruption = SpellRow(corruptionRow, CORRUPTION_FEL_ARMOR_DARK_INTENT);
    SpellEntry const& rainHit = SpellRow(rainHitRow, RAIN_OF_FIRE_HIT);
    SpellEntry const& rain = SpellRow(rainRow, RAIN_OF_FIRE_FEL_ARMOR_DARK_INTENT);

    // The check-proc row: Shadow Bolt's hit and Corruption's tick pass; Rain of Fire's hit (an area spell), a swing
    // and Rain of Fire's own tick (a trigger tick, which deals nothing) do not.
    CHECK(CheckProc(FEL_ARMOR, warlock, &bolt, HIT, NORMAL, 1000));
    CHECK(CheckProc(FEL_ARMOR, warlock, &bolt, HIT, CRIT, 2000));
    CHECK(CheckProc(FEL_ARMOR, warlock, &corruption, TICK, NORMAL, 300));
    CHECK(!CheckProc(FEL_ARMOR, warlock, &rainHit, HIT, NORMAL, 900));
    CHECK(!CheckProc(FEL_ARMOR, warlock, NULL, SWING, NORMAL, 900));
    CHECK(!CheckProc(FEL_ARMOR, warlock, &rain, TICK, NORMAL, 0));
    CHECK(!CheckProc(FEL_ARMOR, warlock, &bolt, HIT, PROC_EX_CAST_END, 0));

    // The on-proc row casts only for the aura's second effect (the dummy) and for an event the check lets through; its
    // exits that cast nothing: the aura's other effects, an area spell's hit, an event of no damage (CANT_TRIGGER), and
    // a heal that comes to 0 (the damage at 3 percent below 34, or a dummy value of 0), FAILED.
    CHECK(OnProcWithProcFlags(FEL_ARMOR, warlock, EFFECT_INDEX_0, &bolt, HIT, NORMAL, 1000, 3) == SPELL_AURA_PROC_CANT_TRIGGER);
    CHECK(OnProcWithProcFlags(FEL_ARMOR, warlock, EFFECT_INDEX_2, &bolt, HIT, NORMAL, 1000, 3) == SPELL_AURA_PROC_CANT_TRIGGER);
    CHECK(OnProcWithProcFlags(FEL_ARMOR, warlock, EFFECT_INDEX_1, &rainHit, HIT, NORMAL, 1000, 3) == SPELL_AURA_PROC_CANT_TRIGGER);
    CHECK(OnProcWithProcFlags(FEL_ARMOR, warlock, EFFECT_INDEX_1, &bolt, HIT, NORMAL, 0, 3) == SPELL_AURA_PROC_CANT_TRIGGER);
    CHECK(OnProcWithProcFlags(FEL_ARMOR, warlock, EFFECT_INDEX_1, NULL, SWING, NORMAL, 1000, 3) == SPELL_AURA_PROC_CANT_TRIGGER);
    CHECK(OnProcWithProcFlags(FEL_ARMOR, warlock, EFFECT_INDEX_1, &bolt, HIT, NORMAL, 33, 3) == SPELL_AURA_PROC_FAILED);
    CHECK(OnProcWithProcFlags(FEL_ARMOR, warlock, EFFECT_INDEX_1, &corruption, TICK, NORMAL, 1000, 0) == SPELL_AURA_PROC_FAILED);
}
