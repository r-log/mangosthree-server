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

/// Tests of the mage's spell scripts that belong to no one mechanic: the rows RegisterMageScripts registers
/// and each file's share of them, the ids of the dummy-effect rows that were the mage's legacy site, the ids the proc hook holds per proc
/// script and the early refusals of the proc scripts, Blink's target count, and the damage-done rows that sit
/// on a dummy aura. The proc scripts' refusals run on bare Creatures (update fields allocated; no map, template
/// or AI), with the effect rows the scripts read added to the effect store as the client's data holds them.
/// The cases of each mechanic are in <spec>/Mage<Mechanic>Test.cpp beside this file.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "spells/classes/mage/Mage.h"
#include "game/spells/classes/mage/MageTestHelpers.h"
#include "spells/handlers/AurasHandlers.h"
#include "spells/handlers/SpellEffectDummyHandlers.h"
#include "spells/handlers/UnitAuraProcHandlerHandlers.h"
#include "spells/data/SpellMgr.h"
#include "spells/hooks/AfterCastHook.h"
#include "spells/hooks/AfterHitHook.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/AuraRemoveHook.h"
#include "spells/hooks/CastStartHook.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/CritChanceHook.h"
#include "spells/hooks/DamageDoneHook.h"
#include "spells/hooks/DummyAuraHook.h"
#include "spells/hooks/DummyEffectHook.h"
#include "spells/hooks/LaunchHook.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/hooks/PeriodicTickHook.h"
#include "spells/hooks/PreHitHook.h"
#include "spells/hooks/SelectTargetsHook.h"

#include <cstddef>
#include <list>
#include <set>
#include <utility>
#include <vector>

using namespace MageTests;

namespace
{
    // The ids each proc script holds at the proc hook: every mage spell with the talent's icon (or class mask) and an
    // aura of the type the script stands for, in the client's data.
    uint32 const IGNITE_IDS[] = { 11119, 11120, 12846 };
    uint32 const MASTER_OF_ELEMENTS_IDS[] = { 29074, 29075 };
    uint32 const ARCANE_POTENCY_IDS[] = { 31571, 31572 };
    uint32 const HOT_STREAK_IDS[] = { 44445 };
    uint32 const BLAZING_SPEED_IDS[] = { 31641, 31642 };
    uint32 const MANA_SHIELD_IDS[] = { 1463 };
    uint32 const OFFENSIVE_STATE_IDS[] = { 79684 };
    uint32 const DEEP_FREEZE_IMMUNITY_IDS[] = { 71761 };

    // The id the Frost cast-start script holds: Frostbolt, whose cast starts Early Frost's lockout.
    uint32 const FROSTBOLT_CAST_START_IDS[] = { 116 };

    // The id the target script holds: the one id the arm named (Blink).
    uint32 const BLINK_IDS[] = { 38194 };

    uint32 const ORB_TARGET_IDS[] = { 82734, 84718 };

    uint32 const IMAGE_TARGET_IDS[] = { 58836 };
}

TEST(MageScripts_TheTableRegistersEveryRowOnce)
{
    // The class-wide file: Polymorph Cast Visual and Blink at the dummy-effect hook, Blink at the target hook and
    // Offensive State at the proc hook; the item file: Persistent Shield and Blessing of Ancient Kings at the proc hook.
    // Fire:
    // Living Bomb at the dummy aura hook, Hot Streak's buff and Mage Ward at the aura-remove hook, Pyromaniac's eight
    // DoTs and two ranks at the aura-apply and aura-remove hooks, Combustion and Impact's spread at the dummy-effect
    // hook, Blast Wave at the after-cast hook, and Frostfire Bolt at the after-hit hook. Frost: Cold Snap at the
    // dummy-effect hook, Ice Block's three ids at the pre-hit hook, the 22 spells
    // Frostburn's mask covers at the damage-done hook, the 26 Shatter's covers at the crit-chance hook, Ice Lance, Deep
    // Freeze, Frostfire Bolt, Fireball, Ice Block and Icy Veins at the launch hook, Frostbolt at the cast-start hook, Frostbolt,
    // Cone of Cold and Blizzard's damage at the after-hit hook, Piercing Chill's chill at the target hook, the Water
    // Elemental's Freeze at the after-cast hook, and Ice Barrier at the aura-apply and aura-remove hooks. At the proc
    // hook, Fire: Ignite, Master of Elements, Hot Streak, Blazing Speed and Impact; Frost: Deep Freeze Immunity State,
    // Fingers of Frost, Permafrost's three ranks and Reactive Barrier's two ranks; Arcane: Arcane Potency, Mana Shield,
    // Nether Vortex and Focus Magic. Arcane also: Mirror Image's tick at the periodic-tick hook, Invisibility's state (32612)
    // at the aura-apply and aura-remove hooks and its fade (66) at the periodic-tick hook, Ritual of Refreshment, Conjure
    // Refreshment, Conjure Mana Gem's eight ranks and the two raid buffs at the dummy-effect hook, Arcane Missiles! at
    // the aura-apply and aura-remove hooks, Arcane
    // Missiles at the aura-apply hook, Torment the Weak's three ranks at the damage-done hook, the seven forms of
    // Polymorph at the aura-apply and aura-remove hooks, Mana Shield at the aura-remove hook, Replenish Mana at the
    // after-cast hook, and Arcane Missiles and Blizzard at the launch hook. The orbs: Flame Orb and Frostfire Orb at the
    // dummy-effect hook, and each orb's scan at the target and dummy-effect hooks. The ring: Ring of Frost at the
    // periodic-tick hook, and the ring's freeze at the target and aura-remove hooks. The images: Mirror Image and Clone
    // Me! at the dummy-effect hook, and Initialize Images at the target hook. Impact, Clearcasting, Arcane Blast's buff,
    // Arcane Potency's two buffs, Fingers of Frost, Brain Freeze, Invocation's two ranks and Reactive Barrier's two
    // ranks also at the check-proc hook; Brain Freeze's buff (57761) at the aura-remove hook. Each file on a table of
    // its own: it registers each of its rows once (it answers its keys and its defaults), every key it registers is a
    // line of goldens/spell_handler_keys.txt, and no key is two files'; no file holds a default.
    struct PerFile
    {
        uint32 (*registerRows)(SpellHandlerRegistry&);
        std::size_t defaults;
    };
    std::vector<PerFile> files = { { &Mage::RegisterClassWide, 0 } };
    for (Mage::ScriptFile const& file : Mage::ScriptFiles())
    {
        files.push_back({ file.registerRows, 0 });
    }
    uint32 answered = 0;
    std::size_t keys = 0;
    std::size_t defaults = 0;
    std::set<std::pair<uint32, uint32> > seen;
    for (PerFile const& file : files)
    {
        SpellHandlerRegistry own;
        uint32 const rows = file.registerRows(own);
        CHECK_EQ(std::size_t(rows), own.Count() + own.CountDefaults());
        CHECK_EQ(own.CountDefaults(), file.defaults);
        for (std::pair<uint32, uint32> const& key : own.Keys())
        {
            CHECK(seen.insert(key).second);
            CHECK(SpellHandlerGolden::Holds(key));
        }
        answered += rows;
        keys += own.Count();
        defaults += own.CountDefaults();
    }

    // RegisterMageScripts registers every file's rows, the sums of theirs.
    SpellHandlerRegistry registry;
    CHECK_EQ(RegisterMageScripts(registry), answered);
    CHECK_EQ(registry.Count(), keys);
    CHECK_EQ(registry.CountDefaults(), defaults);
    CHECK_EQ(registry.CountAt(OnProcHook::Key), std::size_t(28));
    CHECK_EQ(registry.CountAt(CheckProcHook::Key), std::size_t(16));
    CHECK_EQ(registry.CountAt(SelectTargetsHook::Key), std::size_t(6));
    CHECK_EQ(registry.CountAt(DamageDoneHook::Key), std::size_t(25));
    CHECK_EQ(registry.CountAt(CritChanceHook::Key), std::size_t(26));
    CHECK_EQ(registry.CountAt(DummyAuraHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(AuraApplyHook::Key), std::size_t(21));
    CHECK_EQ(registry.CountAt(AuraRemoveHook::Key), std::size_t(26));
    CHECK_EQ(registry.CountAt(PeriodicTickHook::Key), std::size_t(3));
    CHECK_EQ(registry.CountAt(DummyEffectHook::Key), std::size_t(23));
    CHECK_EQ(registry.CountAt(AfterCastHook::Key), std::size_t(3));
    CHECK_EQ(registry.CountAt(LaunchHook::Key), std::size_t(8));
    CHECK_EQ(registry.CountAt(PreHitHook::Key), std::size_t(4));
    CHECK_EQ(registry.CountAt(CastStartHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(AfterHitHook::Key), std::size_t(4));

    // Registering again on the same table changes nothing: every key and default is taken.
    CHECK_EQ(RegisterMageScripts(registry), answered);
    CHECK_EQ(registry.Count(), keys);
    CHECK_EQ(registry.CountDefaults(), defaults);

    // The game's table holds every one of these keys with the same body, and no default.
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    std::vector<std::pair<uint32, uint32> > const mine = registry.Keys();
    std::vector<std::pair<uint32, uint32> > const all = game.Keys();
    CHECK(std::includes(all.begin(), all.end(), mine.begin(), mine.end()));
    CheckRowsInTheGame<DummyEffectHook>(registry, CASTS_DUMMY_IDS);
    CheckRowsInTheGame<LaunchHook>(registry, ICY_VEINS_LAUNCH_IDS);
    CheckRowsInTheGame<PreHitHook>(registry, ICE_BLOCK_PRE_HIT_IDS);
    CheckRowsInTheGame<LaunchHook>(registry, FROST_LAUNCH_IDS);
    CheckRowsInTheGame<LaunchHook>(registry, ICE_BLOCK_LAUNCH_IDS);
    CheckRowsInTheGame<LaunchHook>(registry, ARCANE_POTENCY_CHANNEL_IDS);
    CheckRowsInTheGame<CastStartHook>(registry, FROSTBOLT_CAST_START_IDS);
    CheckRowsInTheGame<AfterCastHook>(registry, WATER_ELEMENTAL_FREEZE_IDS);
    CheckRowsInTheGame<AuraApplyHook>(registry, ICE_BARRIER_IDS);
    CheckRowsInTheGame<AuraRemoveHook>(registry, ICE_BARRIER_IDS);
    CheckRowsInTheGame<CheckProcHook>(registry, REACTIVE_BARRIER_IDS);
    CheckRowsInTheGame<DummyEffectHook>(registry, RITUAL_OF_REFRESHMENT_IDS);
}

TEST(MageScripts_TheIgniteRanksShareOneBodyAtTheProcHook)
{
    SpellHandlerRegistry registry;
    RegisterMageScripts(registry);

    // The three Ignite ranks of the client's data share one body at the proc hook, on this table and the game's; the
    // two ids the client's data lacks (12847, 12848) are a key of no site and no hook.
    SpellHandler<OnProcHook>::Function ignite = OneProcBody(registry, IGNITE_IDS);
    CHECK(ignite != NULL);
    for (std::pair<uint32, uint32> const& key : SpellHandlerRegistry::Game().Keys())
    {
        CHECK(key.second != 12847u && key.second != 12848u);
    }

    // 74396, which the client's data lacks, is a key of no site.
    for (std::pair<uint32, uint32> const& key : SpellHandlerRegistry::Game().Keys())
    {
        CHECK(key.second != 74396u);
    }
}

TEST(MageScripts_TheCastsDummyEffectRowsHoldTheirIdsAndNoMissingOne)
{
    SpellHandlerRegistry registry;
    RegisterMageScripts(registry);

    // Fourteen ids, six bodies: the two raid buffs share one, Conjure Mana Gem's eight ranks share one; Polymorph Cast
    // Visual, Blink, Conjure Refreshment and Cold Snap each have their own.
    typedef SpellHandler<DummyEffectHook>::Function Body;
    Body raidBuff = registry.Find<DummyEffectHook>(1459);
    CHECK(raidBuff != NULL);
    CHECK(registry.Find<DummyEffectHook>(61316) == raidBuff);
    Body manaGem = registry.Find<DummyEffectHook>(759);
    CHECK(manaGem != NULL);
    for (uint32 spellId : { 3552u, 10053u, 10054u, 27101u, 42985u, 42986u, 74624u })
    {
        CHECK(registry.Find<DummyEffectHook>(spellId) == manaGem);
    }
    std::set<Body> bodies;
    for (uint32 spellId : { 32826u, 38194u, 42955u, 11958u })
    {
        bodies.insert(registry.Find<DummyEffectHook>(spellId));
    }
    CHECK(bodies.count(NULL) == 0);
    CHECK(bodies.count(raidBuff) == 0);
    CHECK(bodies.count(manaGem) == 0);
    CHECK_EQ(bodies.size(), std::size_t(4));
    CHECK(raidBuff != manaGem);

    // An id with no row (the warrior's Last Stand) finds nothing, and its dispatch is a miss, so the family's case goes
    // on with nothing changed.
    BareCreature caster;
    SpellRowStorage row;
    int32 value = 90;
    int32 word = 7;
    CHECK(registry.Find<DummyEffectHook>(12975) == NULL);
    DummyEffectContext other(caster, NULL, NULL, NULL, SpellRow(row, 12975), EFFECT_INDEX_1, value, ObjectGuid(), NULL,
                             word);
    SpellHandlerOutcome<void> miss = registry.Dispatch<DummyEffectHook>(12975, other);
    CHECK(miss.IsMiss());
    CHECK(!miss.IsReturn());
    CHECK_EQ(value, int32(90));
    CHECK_EQ(word, int32(7));

    // The bodies that need no live target end the effect with no unit target: Polymorph Cast Visual, Blink, Conjure
    // Refreshment and the raid buffs; Cold Snap ends it for a caster that is no player. None changes the value, the word
    // or the caster.
    for (uint32 spellId : { 32826u, 38194u, 42955u, 1459u, 61316u, 11958u })
    {
        SpellRowStorage own;
        DummyEffectContext ctx(caster, NULL, NULL, NULL, SpellRow(own, spellId), EFFECT_INDEX_0, value, ObjectGuid(),
                               NULL, word);
        SpellHandlerOutcome<void> noTarget = registry.Dispatch<DummyEffectHook>(spellId, ctx);
        CHECK(noTarget.IsReturn());
        CHECK(!noTarget.IsContinue());
    }
    CHECK_EQ(value, int32(90));
    CHECK_EQ(word, int32(7));
    CHECK(caster.Auras().GetSpellAuraHolderMap().empty());

    // The game's table holds the same bodies.
    CheckRowsInTheGame<DummyEffectHook>(registry, CASTS_DUMMY_IDS);
}

TEST(MageScripts_TheProcHookHoldsTheIdsOfEachProcTalentOnce)
{
    SpellHandlerRegistry registry;
    RegisterMageScripts(registry);
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();

    // Each talent's ids share one body, and each talent has its own: 28 ids in 16 bodies, the same in the game's table.
    std::set<SpellHandler<OnProcHook>::Function> bodies;
    bodies.insert(OneProcBody(registry, IGNITE_IDS));
    bodies.insert(OneProcBody(registry, MASTER_OF_ELEMENTS_IDS));
    bodies.insert(OneProcBody(registry, ARCANE_POTENCY_IDS));
    bodies.insert(OneProcBody(registry, HOT_STREAK_IDS));
    bodies.insert(OneProcBody(registry, BLAZING_SPEED_IDS));
    bodies.insert(OneProcBody(registry, MANA_SHIELD_IDS));
    bodies.insert(OneProcBody(registry, PERSISTENT_SHIELD_IDS));
    bodies.insert(OneProcBody(registry, ANCIENT_KINGS_IDS));
    bodies.insert(OneProcBody(registry, OFFENSIVE_STATE_IDS));
    bodies.insert(OneProcBody(registry, DEEP_FREEZE_IMMUNITY_IDS));
    bodies.insert(OneProcBody(registry, FINGERS_OF_FROST_IDS));
    bodies.insert(OneProcBody(registry, IMPACT_IDS));
    bodies.insert(OneProcBody(registry, NETHER_VORTEX_IDS));
    bodies.insert(OneProcBody(registry, PERMAFROST_IDS));
    bodies.insert(OneProcBody(registry, FOCUS_MAGIC_IDS));
    bodies.insert(OneProcBody(registry, REACTIVE_BARRIER_IDS));
    CHECK_EQ(bodies.size(), std::size_t(16));
    std::size_t const ids = sizeof(IGNITE_IDS) / sizeof(uint32) +
                            sizeof(MASTER_OF_ELEMENTS_IDS) / sizeof(uint32) +
                            sizeof(ARCANE_POTENCY_IDS) / sizeof(uint32) + sizeof(HOT_STREAK_IDS) / sizeof(uint32) +
                            sizeof(BLAZING_SPEED_IDS) / sizeof(uint32) + sizeof(MANA_SHIELD_IDS) / sizeof(uint32) +
                            sizeof(PERSISTENT_SHIELD_IDS) / sizeof(uint32) + sizeof(ANCIENT_KINGS_IDS) / sizeof(uint32) +
                            sizeof(OFFENSIVE_STATE_IDS) / sizeof(uint32) +
                            sizeof(DEEP_FREEZE_IMMUNITY_IDS) / sizeof(uint32) + sizeof(FINGERS_OF_FROST_IDS) / sizeof(uint32) +
                            sizeof(IMPACT_IDS) / sizeof(uint32) + sizeof(NETHER_VORTEX_IDS) / sizeof(uint32) +
                            sizeof(PERMAFROST_IDS) / sizeof(uint32) + sizeof(FOCUS_MAGIC_IDS) / sizeof(uint32) +
                            sizeof(REACTIVE_BARRIER_IDS) / sizeof(uint32);
    CHECK_EQ(ids, std::size_t(28));
    CHECK_EQ(registry.CountAt(OnProcHook::Key), ids);
    CHECK_EQ(registry.CountAt(CheckProcHook::Key),
             (sizeof(IMPACT_IDS) + sizeof(CLEARCASTING_IDS) + sizeof(ARCANE_BLAST_BUFF_IDS) +
              sizeof(ARCANE_POTENCY_BUFF_IDS) + sizeof(FINGERS_OF_FROST_IDS) + sizeof(BRAIN_FREEZE_IDS) +
              sizeof(INVOCATION_IDS) + sizeof(REACTIVE_BARRIER_IDS)) / sizeof(uint32));

    // The game's two hooks hold these and the other class scripts' rows alone.
    CHECK_EQ(game.CountAt(OnProcHook::Key), SpellHandlerGolden::RowsWithClassScripts(registry, OnProcHook::Key));
    CHECK_EQ(game.CountAt(CheckProcHook::Key), SpellHandlerGolden::RowsWithClassScripts(registry, CheckProcHook::Key));

    // No script stands for spells no 4.3.4 proc reaches: Burnout's five ranks (no dummy aura), Combustion (11129
    // applies no aura), 28682 (absent from the client's data) and Magic Absorption's two ranks (29441, 29444), a talent
    // no 4.3.4 tree, trainer or spell gives. Arcane Blast's buff (36032) holds no proc script: its check-proc script
    // lets the engine's own handling spend its charge.
    for (uint32 spellId : { 44449u, 44469u, 44470u, 44471u, 44472u, 11129u, 28682u, 29441u, 29444u })
    {
        CHECK(game.Find<OnProcHook>(spellId) == NULL);
        CHECK(game.Find<CheckProcHook>(spellId) == NULL);
    }
    CHECK(game.Find<OnProcHook>(36032) == NULL);

    // Improved Hot Streak (44446, 44448) holds no script: its procs cast nothing; Hot Streak's script reads its rank
    // from the caster's auras by id.
    for (uint32 spellId : { 44446u, 44448u })
    {
        CHECK(game.Find<OnProcHook>(spellId) == NULL);
        CHECK(game.Find<CheckProcHook>(spellId) == NULL);
    }

    // The proc-trigger scripts end the proc themselves (Mage::CastProcTriggerSpell): no row and no default of the
    // legacy site of trigger spells, which the proc-trigger handler dispatches for the spell it casts, answers for the
    // spells they cast: Blazing Speed's 31643, Persistent Shield's 26470, Deep Freeze's damage 71757, Fingers of
    // Frost's 44544 and Reactive Barrier's 86347 and 11426.
    for (uint32 spellId : { 31643u, 26470u, 71757u, 44544u, 86347u, 11426u })
    {
        CHECK(game.Find<ProcTriggerSpellAuraProcTriggeredSite>(spellId) == NULL);
    }
    CHECK(game.FindDefault<ProcTriggerSpellAuraProcTriggeredSite>() == NULL);

    // Of the holders of icon 32, Ice Barrier (11426) holds a script at the aura-apply and the aura-remove hooks, and
    // 98864 and Glyph of Ice Barrier (63095) none.
    for (uint32 spellId : { 11426u, 98864u, 63095u })
    {
        CHECK((game.Find<AuraApplyHook>(spellId) != NULL) == (spellId == 11426u));
        CHECK((game.Find<AuraRemoveHook>(spellId) != NULL) == (spellId == 11426u));
    }
}

TEST(MageScripts_TheProcScriptsKeepTheirEarlyRefusals)
{
    AddProcEffectRows();
    SpellHandlerRegistry registry;
    RegisterMageScripts(registry);
    BareCreature owner;
    HolderStorage storage;
    SpellAuraHolder& holder = EmptyHolder(storage);

    // Master of Elements and Arcane Potency: an event with no spell is refused.
    SpellHandlerOutcome<SpellAuraProcResult> noSpell = Proc(registry, owner, 29074, EFFECT_INDEX_0, holder, NULL, PROC_EX_CRITICAL_HIT, 15);
    CHECK(noSpell.IsReturn());
    CHECK_EQ(int(noSpell.GetValue()), int(SPELL_AURA_PROC_FAILED));
    noSpell = Proc(registry, owner, 31571, EFFECT_INDEX_0, holder, NULL, PROC_EX_NONE, 7);
    CHECK(noSpell.IsReturn());
    CHECK_EQ(int(noSpell.GetValue()), int(SPELL_AURA_PROC_FAILED));

    // Hot Streak: effect 1 does nothing; effect 0 refuses an event with no spell; a crit of Pyroblast! (92315) neither
    // counts for nor breaks the streak; a hit that does not crit starts the count again. None of these casts.
    AuraHandle(holder).ScriptWord(EFFECT_INDEX_0) = 1;
    SpellHandlerOutcome<SpellAuraProcResult> streak = Proc(registry, owner, 44445, EFFECT_INDEX_1, holder, NULL, PROC_EX_CRITICAL_HIT, 25);
    CHECK(streak.IsReturn());
    CHECK_EQ(int(streak.GetValue()), int(SPELL_AURA_PROC_OK));
    CHECK_EQ(AuraHandle(holder).ScriptWord(EFFECT_INDEX_0), int32(1));
    streak = Proc(registry, owner, 44445, EFFECT_INDEX_0, holder, NULL, PROC_EX_CRITICAL_HIT, 33);
    CHECK(streak.IsReturn());
    CHECK_EQ(int(streak.GetValue()), int(SPELL_AURA_PROC_FAILED));
    CHECK_EQ(AuraHandle(holder).ScriptWord(EFFECT_INDEX_0), int32(1));
    SpellRowStorage eventRow;
    streak = Proc(registry, owner, 44445, EFFECT_INDEX_0, holder, &SpellRow(eventRow, 92315), PROC_EX_CRITICAL_HIT, 33);
    CHECK(streak.IsReturn());
    CHECK_EQ(int(streak.GetValue()), int(SPELL_AURA_PROC_OK));
    CHECK_EQ(AuraHandle(holder).ScriptWord(EFFECT_INDEX_0), int32(1));
    streak = Proc(registry, owner, 44445, EFFECT_INDEX_0, holder, &SpellRow(eventRow, 133), PROC_EX_NORMAL_HIT, 33);
    CHECK(streak.IsReturn());
    CHECK_EQ(int(streak.GetValue()), int(SPELL_AURA_PROC_OK));
    CHECK_EQ(AuraHandle(holder).ScriptWord(EFFECT_INDEX_0), int32(0));

    // Blazing Speed: with no Blazing Speed buff (31643) in the spell store the proc is refused, as the proc-trigger
    // handler refuses a trigger spell the store lacks.
    SpellHandlerOutcome<SpellAuraProcResult> noBuff = Proc(registry, owner, 31641, EFFECT_INDEX_0, holder, NULL, PROC_EX_NORMAL_HIT, 0);
    CHECK(noBuff.IsReturn());
    CHECK_EQ(int(noBuff.GetValue()), int(SPELL_AURA_PROC_FAILED));

    // Mana Shield (Incanter's Regalia): an owner that is no player is refused.
    SpellHandlerOutcome<SpellAuraProcResult> notPlayer = Proc(registry, owner, 1463, EFFECT_INDEX_0, holder, NULL, PROC_EX_NORMAL_HIT, 0);
    CHECK(notPlayer.IsReturn());
    CHECK_EQ(int(notPlayer.GetValue()), int(SPELL_AURA_PROC_FAILED));

    // Deep Freeze Immunity State: an event with no creature victim is refused.
    SpellHandlerOutcome<SpellAuraProcResult> noCreature = Proc(registry, owner, 71761, EFFECT_INDEX_0, holder, NULL, PROC_EX_NORMAL_HIT, 0);
    CHECK(noCreature.IsReturn());
    CHECK_EQ(int(noCreature.GetValue()), int(SPELL_AURA_PROC_FAILED));

    // Fingers of Frost: an amount of 0 is a chance of 0, so the roll refuses the proc.
    SpellHandlerOutcome<SpellAuraProcResult> noChance = Proc(registry, owner, 83074, EFFECT_INDEX_0, holder, NULL, PROC_EX_NORMAL_HIT, 0);
    CHECK(noChance.IsReturn());
    CHECK_EQ(int(noChance.GetValue()), int(SPELL_AURA_PROC_FAILED));

    // Offensive State: the aura's amount is its chance, so an amount of 0 is refused by the roll; an owner that holds
    // Hot Streak (44445) cannot trigger it at all, whatever the amount, and no charge or cooldown follows.
    noChance = Proc(registry, owner, 79684, EFFECT_INDEX_0, holder, NULL, PROC_EX_NORMAL_HIT, 0);
    CHECK(noChance.IsReturn());
    CHECK_EQ(int(noChance.GetValue()), int(SPELL_AURA_PROC_FAILED));
    HolderStorage hotStreakStorage;
    owner.HoldAura(44445, EmptyHolder(hotStreakStorage));
    CHECK(owner.Auras().HasAura(44445));
    for (int32 amount : { 0, 40, 100 })
    {
        SpellHandlerOutcome<SpellAuraProcResult> silent = Proc(registry, owner, 79684, EFFECT_INDEX_0, holder, NULL, PROC_EX_NORMAL_HIT, amount);
        CHECK(silent.IsReturn());
        CHECK_EQ(int(silent.GetValue()), int(SPELL_AURA_PROC_CANT_TRIGGER));
    }
}

TEST(MageScripts_BlinkKeepsOneTarget)
{
    SpellHandlerRegistry registry;
    RegisterMageScripts(registry);
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    for (uint32 spellId : BLINK_IDS)
    {
        CHECK(registry.Find<SelectTargetsHook>(spellId) != NULL);
        CHECK(game.Find<SelectTargetsHook>(spellId) == registry.Find<SelectTargetsHook>(spellId));
    }
    for (uint32 spellId : ORB_TARGET_IDS)
    {
        CHECK(registry.Find<SelectTargetsHook>(spellId) != NULL);
        CHECK(game.Find<SelectTargetsHook>(spellId) == registry.Find<SelectTargetsHook>(spellId));
    }
    for (uint32 spellId : IMAGE_TARGET_IDS)
    {
        CHECK(registry.Find<SelectTargetsHook>(spellId) != NULL);
        CHECK(game.Find<SelectTargetsHook>(spellId) == registry.Find<SelectTargetsHook>(spellId));
    }
    // The mage's rows at the target hook also hold Piercing Chill's chill (83154); the game's hook holds them and the
    // other class scripts' rows alone, the haste spells' lockout script among them.
    CHECK_EQ(registry.CountAt(SelectTargetsHook::Key), sizeof(BLINK_IDS) / sizeof(uint32) +
                                                       sizeof(ORB_TARGET_IDS) / sizeof(uint32) +
                                                       sizeof(RING_FREEZE_IDS) / sizeof(uint32) +
                                                       sizeof(PIERCING_CHILL_CHILL_IDS) / sizeof(uint32) +
                                                       sizeof(IMAGE_TARGET_IDS) / sizeof(uint32));
    CHECK_EQ(game.CountAt(SelectTargetsHook::Key),
             SpellHandlerGolden::RowsWithClassScripts(registry, SelectTargetsHook::Key));

    // Blink sets the count the cut after the hook keeps to one and continues, so the cut runs; the list is untouched.
    BareCreature caster;
    BareCreature first;
    BareCreature second;
    SpellRowStorage row;
    std::list<Unit*> targets;
    targets.push_back(&first);
    targets.push_back(&second);
    uint32 maxTargets = 0;
    SelectTargetsContext ctx(caster, SpellRow(row, 38194), EFFECT_INDEX_0, TARGET_ALL_ENEMY_IN_AREA, targets, maxTargets);
    CHECK(registry.Dispatch<SelectTargetsHook>(38194, ctx).IsContinue());
    CHECK_EQ(maxTargets, uint32(1));
    CHECK_EQ(targets.size(), std::size_t(2));
}

TEST(MageScripts_OnlyTheDamageDoneRowsMeantForEverySpellOfTheirHolderSitOnADummyAura)
{
    // The engine runs a damage-done row for the damage spell and again for each dummy aura its caster holds, keyed by
    // that aura's spell, so a row keyed by a spell that applies a dummy aura also runs for every other spell of a unit
    // holding it. Every damage-done key of the game's table with the auras its spell applies (any effect, any target;
    // Spell.dbc and SpellEffect.dbc of build 15595): only the rows meant to run that way apply SPELL_AURA_DUMMY, and
    // each checks the damage spell itself: Torment the Weak's three ranks, the Shadow Orbs 77487 (Mind Blast's and
    // Mind Spike's direct hits only), Mind Melt's two ranks 14910 and 33371 (Shadow Word: Death's direct hit only) and
    // the warlock's Death's Embrace rows on Bane of Agony 980, Seed of Corruption 27243 and Haunt 48181, each of which
    // raises the damage of its own spell only (and runs once for it: the loop skips a dummy aura of the spell being
    // dealt), and Fire and Brimstone's three ranks 47266 to 47268 (a dummy aura and a spell modifier each), whose row
    // tests the damage spell itself (Incinerate's and Chaos Bolt's direct hit at a target that holds the caster's
    // Immolate). Smite's row (585, Glyph of Smite), Lava Lash's (60103, the Flametongue bonus) and Judgement of Truth's
    // (31804, the Censure stacks) apply no aura, and
    // the shaman's seven heal rows (Nature's Blessing on 331, 1064, 8004, 61295, 73685 and 77472, and Healing Rain's
    // split on 73921) sit on spells with no dummy aura (Riptide's periodic heal, Unleash Life's two spell
    // modifiers). Holy Radiance's two heal rows (82327 and its pulse 86452, the split past six allies) sit on a
    // periodic dummy aura (aura 226, not the dummy aura 4) and on a heal, and Word of Glory's (85673, the charges)
    // on a heal and its periodic heal (aura 8), Light of Dawn's (85222, the charges) on two plain heals, and Ancient
    // Fury's (86704, the stacks over the units) on a plain damage
    // spell. The death knight's strikes that count his diseases and Death Strike's two (45902, 49020, 49998, 50463,
    // 55050, 61895, 66188, 66198 and 66215) apply no aura, and neither do Merciless Combat's Icy Touch, Howling
    // Blast and Frost Strike (45477, 49184, 49143 and 66196), and Rend and Tear's Shred and Maul (5221 and
    // 6807). The rogue's four finishers that Revealing Strike strengthens (1943, 2098, 26679 and 32645) hold no dummy
    // aura. Nourish's heal row (50464) is a plain heal too, as are Atonement's two heals (81751, 94472, Twin
    // Disciplines taken out of the done multiplier). A new key fails here until its auras are listed.
    struct KeyAuras
    {
        uint32 spellId;
        uint32 auras[2];
    };
    KeyAuras const keys[] =
    {
        { 116, { 33, 118 } },   { 120, { 33, 118 } },   { 122, { 26, 0 } },     { 133, { 0, 0 } },
        { 172, { 3, 0 } },      { 331, { 0, 0 } },      { 585, { 0, 0 } },      { 603, { 3, 0 } },
        { 686, { 0, 0 } },      { 689, { 3, 0 } },      { 980, { 3, 4 } },      { 1064, { 0, 0 } },
        { 1120, { 3, 0 } },     { 1449, { 0, 0 } },
        { 2120, { 3, 0 } },     { 2136, { 0, 0 } },     { 2912, { 0, 0 } },     { 2948, { 0, 0 } },
        { 6789, { 7, 0 } },
        { 7268, { 0, 0 } },     { 7814, { 0, 0 } },     { 8004, { 0, 0 } },     { 11113, { 33, 0 } },
        { 11366, { 3, 0 } },
        { 14910, { 4, 42 } },   { 17877, { 0, 0 } },    { 27243, { 3, 4 } },    { 27285, { 0, 0 } },
        { 29447, { 4, 0 } },    { 30108, { 3, 0 } },    { 30283, { 12, 0 } },   { 30451, { 0, 0 } },
        { 30455, { 0, 0 } },    { 31661, { 5, 0 } },    { 31804, { 0, 0 } },    { 32379, { 0, 0 } },
        { 32409, { 3, 0 } },
        { 33371, { 4, 231 } },  { 34913, { 0, 0 } },    { 42208, { 0, 0 } },    { 44425, { 0, 0 } },
        { 44461, { 0, 0 } },    { 44614, { 33, 3 } },   { 47266, { 4, 107 } },  { 47267, { 4, 107 } },
        { 47268, { 4, 107 } },  { 47897, { 0, 0 } },    { 45902, { 0, 0 } },    { 49020, { 0, 0 } },
        { 49998, { 0, 0 } },    { 50463, { 0, 0 } },    { 50464, { 0, 0 } },    { 55050, { 0, 0 } },
        { 61895, { 0, 0 } },
        { 66188, { 0, 0 } },    { 66198, { 0, 0 } },    { 66215, { 0, 0 } },
        { 48181, { 4, 271 } },  { 53600, { 0, 0 } },
        { 54049, { 0, 0 } },    { 55339, { 4, 0 } },    { 55340, { 4, 0 } },    { 60103, { 0, 0 } },
        { 61295, { 8, 0 } },    { 71757, { 0, 0 } },    { 73685, { 108, 0 } },  { 73921, { 0, 0 } },
        { 77472, { 0, 0 } },    { 77487, { 4, 0 } },
        { 82327, { 226, 0 } },  { 85222, { 0, 0 } },    { 85673, { 8, 0 } },    { 86452, { 0, 0 } },
        { 86704, { 0, 0 } },
        { 87385, { 0, 0 } },    { 88148, { 3, 0 } },    { 89420, { 3, 0 } },
        { 92315, { 3, 0 } },
        { 81751, { 0, 0 } },    { 94472, { 0, 0 } },
        { 45477, { 0, 0 } },    { 49143, { 0, 0 } },    { 49184, { 0, 0 } },    { 66196, { 0, 0 } },
        { 5221, { 0, 0 } },     { 6807, { 0, 0 } },
        { 16827, { 0, 0 } },    { 17253, { 0, 0 } },    { 49966, { 0, 0 } },
        { 1943, { 3, 0 } },     { 2098, { 0, 0 } },     { 26679, { 33, 0 } },   { 32645, { 108, 107 } },
    };
    uint32 const dummyAuraKeys[] = { 14910, 33371, 77487, 980, 27243, 48181, 47266, 47267, 47268 };
    std::set<uint32> listed;
    for (KeyAuras const& key : keys)
    {
        listed.insert(key.spellId);
        bool const dummy = key.auras[0] == uint32(SPELL_AURA_DUMMY) || key.auras[1] == uint32(SPELL_AURA_DUMMY);
        bool everySpell = false;
        for (uint32 rank : TORMENT_THE_WEAK_IDS)
        {
            everySpell = everySpell || rank == key.spellId;
        }
        for (uint32 id : dummyAuraKeys)
        {
            everySpell = everySpell || id == key.spellId;
        }
        CHECK(dummy == everySpell);
    }

    std::set<uint32> registered;
    for (std::pair<uint32, uint32> const& key : SpellHandlerRegistry::Game().Keys())
    {
        if (key.first == DamageDoneHook::Key)
        {
            registered.insert(key.second);
        }
    }
    CHECK_EQ(registered.size(), std::size_t(93));
    CHECK(registered == listed);
}
