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

/// Tests of the warlock's Fel Armor and Dark Intent files: demonology/FelArmor.cpp and affliction/DarkIntent.cpp: the
/// rows they register, in the game's table too; which events heal for Fel Armor (a hit or a tick of a single-target
/// spell that dealt damage; an area spell's, a heal tick, a cast end, a swing and an event of no damage refused) and
/// the heal's points; the ten variants of Dark Intent by class and the none a demon receives; which events give a
/// stack (a critical periodic tick; a direct critical hit refused); and the rows run on bare Creatures (update fields
/// allocated; no world, map, template or AI) wherever they cast nothing. A row that would cast needs a world and a
/// player, which no unit test has: scenarios 1309 and 1310 record the heals, the link and the stacks in play. A
/// demon's hit is its own event, which no aura of the warlock sees (Unit::ProcDamageAndSpell runs on the attacker's own
/// holders), so a demon's hit has no gate here: 1309 records Shadow Bite.

#include "TestHarness.h"
#include "spells/classes/warlock/affliction/DarkIntent.h"
#include "spells/classes/warlock/demonology/FelArmor.h"
#include "spells/SpellScriptHooks.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/data/SpellMgr.h"
#include "spells/auras/SpellAuras.h"
#include "spells/SpellCooldownMgr.h"
#include "Creature.h"
#include "DBCStores.h"
#include "DBCStructure.h"
#include "ObjectGuid.h"

#include <cstddef>

namespace
{
    uint32 const FEL_ARMOR = 28176;
    uint32 const FEL_ARMOR_HEAL = 96379;
    uint32 const TARGET_LINK = 85767;
    uint32 const WARLOCK_LINK = 85768;
    uint32 const DARK_INTENT = 80398;
    // Stand-ins for Shadow Bolt, Corruption, Rain of Fire's hit and Rain of Fire: ids no other test or store holds, since the
    // effect table the tests add to is global.
    uint32 const SHADOW_BOLT = 3000001;
    uint32 const CORRUPTION = 3000002;
    uint32 const RAIN_OF_FIRE_HIT = 3000003;
    uint32 const RAIN_OF_FIRE = 3000004;

    // The flags of a harmful spell's hit, of a damage over time's tick, of a heal over time's tick, of a helpful spell's
    // hit and of a swing, and the extras that go with them.
    uint32 const HIT = PROC_FLAG_SUCCESSFUL_NEGATIVE_SPELL_HIT;
    uint32 const TICK = PROC_FLAG_ON_DO_PERIODIC;
    uint32 const HELP = PROC_FLAG_SUCCESSFUL_POSITIVE_SPELL;
    uint32 const TAKEN_TICK = PROC_FLAG_ON_TAKE_PERIODIC;
    uint32 const SWING = PROC_FLAG_SUCCESSFUL_MELEE_HIT;
    uint32 const NORMAL = PROC_EX_NORMAL_HIT;
    uint32 const CRIT = PROC_EX_CRITICAL_HIT;
    uint32 const HEAL_TICK = PROC_EX_PERIODIC_POSITIVE;

    // A creature with its update fields allocated and no world, map, template or AI.
    class BareCreature : public Creature
    {
        public:
            BareCreature()
            {
                _InitValues();
            }

            ~BareCreature()
            {
                delete[] m_uint32Values;
                m_uint32Values = NULL;
            }

            // His class, as a unit's class byte holds it.
            void BeClass(uint8 classId)
            {
                SetByteValue(UNIT_FIELD_BYTES_0, 1, classId);
            }
    };

    struct SpellRowStorage
    {
        alignas(SpellEntry) unsigned char bytes[sizeof(SpellEntry)];
    };

    struct HolderStorage
    {
        alignas(SpellAuraHolder) unsigned char bytes[sizeof(SpellAuraHolder)];
    };

    // A Spell.dbc row with only its id, which the contexts name; it is not in the spell store.
    SpellEntry const& SpellRow(SpellRowStorage& storage, uint32 spellId)
    {
        for (unsigned char& byte : storage.bytes)
        {
            byte = 0;
        }
        SpellEntry* row = reinterpret_cast<SpellEntry*>(storage.bytes);
        row->ID = spellId;
        return *row;
    }

    // A holder's storage without its constructor, every byte 0: it has no aura and is only named by the contexts.
    SpellAuraHolder& EmptyHolder(HolderStorage& storage)
    {
        for (unsigned char& byte : storage.bytes)
        {
            byte = 0;
        }
        return *reinterpret_cast<SpellAuraHolder*>(storage.bytes);
    }

    // The first effect of a spell, aimed at `first` and `second`, in the spell effect table.
    void StoreEffect(SpellEffectEntry& effect, uint32 spellId, uint32 first, uint32 second)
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
        StoreEffect(bolt, SHADOW_BOLT, TARGET_CHAIN_DAMAGE, 0);
        StoreEffect(corruption, CORRUPTION, TARGET_CHAIN_DAMAGE, 0);
        StoreEffect(rain, RAIN_OF_FIRE_HIT, 76, TARGET_ALL_ENEMY_IN_AREA_INSTANT);
    }

    // The check-proc row of `spellId` for an event of `procSpell` held by `owner`.
    bool CheckProc(uint32 spellId, BareCreature& owner, SpellEntry const* procSpell, uint32 procFlag, uint32 procEx,
                   uint32 damage)
    {
        SpellRowStorage auraRow;
        HolderStorage storage;
        SpellAuraHolder& holder = EmptyHolder(storage);
        CheckProcContext ctx(owner, NULL, SpellRow(auraRow, spellId), AuraHandle(holder), procSpell, procFlag, procEx,
                             damage);
        SpellHandlerOutcome<bool> outcome = SpellHandlerRegistry::Game().Dispatch<CheckProcHook>(spellId, ctx);
        CHECK(outcome.IsReturn());
        return outcome.GetValue();
    }

    // The on-proc row of `spellId` for an event of `procSpell` at effect `index` of the aura held by `owner`, whose
    // amount is `amount`.
    SpellAuraProcResult OnProc(uint32 spellId, BareCreature& owner, SpellEffectIndex index, SpellEntry const* procSpell,
                               uint32 procFlag, uint32 procEx, uint32 damage, int32 amount)
    {
        SpellRowStorage auraRow;
        HolderStorage storage;
        SpellAuraHolder& holder = EmptyHolder(storage);
        SpellCooldownMgr cooldowns;
        OnProcContext ctx(owner, NULL, SpellRow(auraRow, spellId), index, AuraHandle(holder), procSpell, procFlag,
                          procEx, damage, amount, ObjectGuid(), 0, NULL, cooldowns);
        SpellHandlerOutcome<SpellAuraProcResult> outcome = SpellHandlerRegistry::Game().Dispatch<OnProcHook>(spellId, ctx);
        CHECK(outcome.IsReturn());
        return outcome.GetValue();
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
    BareCreature warlock;
    SpellRowStorage boltRow, corruptionRow, rainHitRow, rainRow;
    SpellEntry const& bolt = SpellRow(boltRow, SHADOW_BOLT);
    SpellEntry const& corruption = SpellRow(corruptionRow, CORRUPTION);
    SpellEntry const& rainHit = SpellRow(rainHitRow, RAIN_OF_FIRE_HIT);
    SpellEntry const& rain = SpellRow(rainRow, RAIN_OF_FIRE);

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
    CHECK(OnProc(FEL_ARMOR, warlock, EFFECT_INDEX_0, &bolt, HIT, NORMAL, 1000, 3) == SPELL_AURA_PROC_CANT_TRIGGER);
    CHECK(OnProc(FEL_ARMOR, warlock, EFFECT_INDEX_2, &bolt, HIT, NORMAL, 1000, 3) == SPELL_AURA_PROC_CANT_TRIGGER);
    CHECK(OnProc(FEL_ARMOR, warlock, EFFECT_INDEX_1, &rainHit, HIT, NORMAL, 1000, 3) == SPELL_AURA_PROC_CANT_TRIGGER);
    CHECK(OnProc(FEL_ARMOR, warlock, EFFECT_INDEX_1, &bolt, HIT, NORMAL, 0, 3) == SPELL_AURA_PROC_CANT_TRIGGER);
    CHECK(OnProc(FEL_ARMOR, warlock, EFFECT_INDEX_1, NULL, SWING, NORMAL, 1000, 3) == SPELL_AURA_PROC_CANT_TRIGGER);
    CHECK(OnProc(FEL_ARMOR, warlock, EFFECT_INDEX_1, &bolt, HIT, NORMAL, 33, 3) == SPELL_AURA_PROC_FAILED);
    CHECK(OnProc(FEL_ARMOR, warlock, EFFECT_INDEX_1, &corruption, TICK, NORMAL, 1000, 0) == SPELL_AURA_PROC_FAILED);
}

TEST(WarlockFelArmorDarkIntent_TheTenVariantsAreTheClassesAndADemonReceivesNone)
{
    // One variant of the client's data for each of the ten classes, each a spell of its own.
    struct Pair
    {
        uint32 classId;
        uint32 variant;
    };
    Pair const pairs[] =
    {
        { CLASS_WARRIOR, 94313 }, { CLASS_PALADIN, 94323 }, { CLASS_HUNTER, 94320 }, { CLASS_ROGUE, 94324 },
        { CLASS_PRIEST, 94311 }, { CLASS_DEATH_KNIGHT, 94312 }, { CLASS_SHAMAN, 94319 }, { CLASS_MAGE, 85759 },
        { CLASS_WARLOCK, 94310 }, { CLASS_DRUID, 94318 },
    };
    for (Pair const& pair : pairs)
    {
        CHECK_EQ(Warlock::DarkIntentVariant(pair.classId), pair.variant);
    }
    for (std::size_t i = 0; i < sizeof(pairs) / sizeof(pairs[0]); ++i)
    {
        for (std::size_t j = i + 1; j < sizeof(pairs) / sizeof(pairs[0]); ++j)
        {
            CHECK(pairs[i].variant != pairs[j].variant);
        }
    }
    // Class 0, the class number no class has (10) and one past the last: none.
    CHECK_EQ(Warlock::DarkIntentVariant(0), uint32(0));
    CHECK_EQ(Warlock::DarkIntentVariant(10), uint32(0));
    CHECK_EQ(Warlock::DarkIntentVariant(12), uint32(0));
    CHECK_EQ(Warlock::DarkIntentVariant(255), uint32(0));

    // A demon (a creature) has a class of its template's, and gets none whichever it is; a player gets his class's.
    BareCreature demon;
    for (uint32 classId : { uint32(CLASS_WARRIOR), uint32(CLASS_MAGE), uint32(CLASS_WARLOCK), uint32(CLASS_ROGUE) })
    {
        demon.BeClass(uint8(classId));
        CHECK_EQ(Warlock::DarkIntentVariantOf(demon), uint32(0));
    }
}

TEST(WarlockFelArmorDarkIntent_OnlyACriticalPeriodicTickGivesAStack)
{
    // A critical tick of damage or of healing: a stack.
    CHECK(Warlock::DarkIntentTakes(TICK, CRIT));
    CHECK(Warlock::DarkIntentTakes(TICK, CRIT | HEAL_TICK));
    CHECK(Warlock::DarkIntentTakes(TICK | HELP, CRIT));

    // A tick that did not crit, a direct critical hit or heal (the 2011-04-27 hotfix), a critical tick he takes, a
    // critical swing, a miss and nothing: none.
    CHECK(!Warlock::DarkIntentTakes(TICK, NORMAL));
    CHECK(!Warlock::DarkIntentTakes(TICK, NORMAL | HEAL_TICK));
    CHECK(!Warlock::DarkIntentTakes(HIT, CRIT));
    CHECK(!Warlock::DarkIntentTakes(HELP, CRIT));
    CHECK(!Warlock::DarkIntentTakes(HELP, CRIT | HEAL_TICK));
    CHECK(!Warlock::DarkIntentTakes(TAKEN_TICK, CRIT));
    CHECK(!Warlock::DarkIntentTakes(SWING, CRIT));
    CHECK(!Warlock::DarkIntentTakes(TICK, PROC_EX_RESIST));
    CHECK(!Warlock::DarkIntentTakes(0, 0));

    // The target gains a third of the variant's own 3.
    CHECK_EQ(Warlock::DarkIntentTargetPercent(), 1);
}

TEST(WarlockFelArmorDarkIntent_TheLinksRowsGateOnTheTickAndCastNothingElse)
{
    BareCreature holder;
    SpellRowStorage boltRow, corruptionRow;
    SpellEntry const& bolt = SpellRow(boltRow, SHADOW_BOLT);
    SpellEntry const& corruption = SpellRow(corruptionRow, CORRUPTION);

    // The check-proc row of both links: a critical periodic tick passes; a direct critical hit and heal, an ordinary
    // tick and a swing do not.
    for (uint32 link : { TARGET_LINK, WARLOCK_LINK })
    {
        CHECK(CheckProc(link, holder, &corruption, TICK, CRIT, 400));
        CHECK(CheckProc(link, holder, &corruption, TICK, CRIT | HEAL_TICK, 400));
        CHECK(!CheckProc(link, holder, &bolt, HIT, CRIT, 4000));
        CHECK(!CheckProc(link, holder, &bolt, HELP, CRIT, 4000));
        CHECK(!CheckProc(link, holder, &corruption, TICK, NORMAL, 400));
        CHECK(!CheckProc(link, holder, NULL, SWING, CRIT, 400));
    }

    // The on-proc row of both links casts nothing for an event the check refuses and for an effect but the first:
    // CANT_TRIGGER.
    for (uint32 link : { TARGET_LINK, WARLOCK_LINK })
    {
        CHECK(OnProc(link, holder, EFFECT_INDEX_0, &bolt, HIT, CRIT, 4000, 3) == SPELL_AURA_PROC_CANT_TRIGGER);
        CHECK(OnProc(link, holder, EFFECT_INDEX_0, &corruption, TICK, NORMAL, 400, 3) == SPELL_AURA_PROC_CANT_TRIGGER);
        CHECK(OnProc(link, holder, EFFECT_INDEX_1, &corruption, TICK, CRIT, 400, 3) == SPELL_AURA_PROC_CANT_TRIGGER);
        CHECK(OnProc(link, holder, EFFECT_INDEX_2, &corruption, TICK, CRIT, 400, 3) == SPELL_AURA_PROC_CANT_TRIGGER);
    }
}

TEST(WarlockFelArmorDarkIntent_TheLinksRowsCastAndRemoveNothingWithoutACasterOrALink)
{
    // The aura-apply row of 85767 casts nothing before the add (`real` false), for a target that is its own caster and
    // for no caster; the aura-remove rows take nothing off for a holder with no caster found. A bare creature has no
    // world to cast in, so a cast here would not return.
    BareCreature warlock;
    BareCreature friendUnit;
    SpellRowStorage linkRow;
    HolderStorage storage;
    SpellAuraHolder& holder = EmptyHolder(storage);
    SpellEntry const& link = SpellRow(linkRow, TARGET_LINK);

    AuraApplyContext before(friendUnit, &warlock, link, AuraHandle(holder), false);
    CHECK(SpellHandlerRegistry::Game().Dispatch<AuraApplyHook>(TARGET_LINK, before).IsContinue());
    AuraApplyContext self(warlock, &warlock, link, AuraHandle(holder), true);
    CHECK(SpellHandlerRegistry::Game().Dispatch<AuraApplyHook>(TARGET_LINK, self).IsContinue());
    AuraApplyContext orphan(friendUnit, NULL, link, AuraHandle(holder), true);
    CHECK(SpellHandlerRegistry::Game().Dispatch<AuraApplyHook>(TARGET_LINK, orphan).IsContinue());

    for (uint32 spellId : { TARGET_LINK, WARLOCK_LINK })
    {
        SpellRowStorage row;
        for (AuraRemoveMode mode : { AURA_REMOVE_BY_DEFAULT, AURA_REMOVE_BY_STACK, AURA_REMOVE_BY_CANCEL,
                                     AURA_REMOVE_BY_DISPEL, AURA_REMOVE_BY_DEATH, AURA_REMOVE_BY_EXPIRE })
        {
            AuraRemoveContext ctx(friendUnit, NULL, SpellRow(row, spellId), AuraHandle(holder), mode);
            CHECK(SpellHandlerRegistry::Game().Dispatch<AuraRemoveHook>(spellId, ctx).IsContinue());
        }
    }
}
