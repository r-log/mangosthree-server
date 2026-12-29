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

/// Tests of the mage's Impact, the script of spells/classes/mage/fire/Impact.cpp:
/// its leaves and its rows at the hooks it registers them on, as the client's data holds the spells
/// they name.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "spells/classes/mage/Mage.h"
#include "spells/classes/mage/fire/Impact.h"
#include "game/spells/classes/mage/MageTestHelpers.h"
#include "session/WorldSession.h"
#include "entities/player/ClientCallbacks.h"
#include "spells/data/SpellMgr.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/DummyEffectHook.h"
#include "spells/SpellCooldownMgr.h"
#include "entities/unit/UnitCasting.h"
#include "Utilities/WorldClock.h"

#include <cstddef>
#include <ctime>
#include <vector>

using namespace MageTests;

namespace
{
    // Impact's proc-trigger effect as the client's data holds it, effect 0 of both ranks with the Impact buff (64343) as
    // its trigger spell, put into the effect store once for the rest of the run; no other test uses these ids. The
    // buff itself is not in the test's spell store.
    void AddImpactEffectRows()
    {
        static SpellEffectEntry effects[sizeof(IMPACT_IDS) / sizeof(IMPACT_IDS[0])];
        static bool added = false;
        if (added)
        {
            return;
        }
        added = true;
        for (std::size_t i = 0; i < sizeof(IMPACT_IDS) / sizeof(IMPACT_IDS[0]); ++i)
        {
            effects[i] = SpellEffectEntry();
            effects[i].SpellID = IMPACT_IDS[i];
            effects[i].EffectIndex = EFFECT_INDEX_0;
            effects[i].Effect = SPELL_EFFECT_APPLY_AURA;
            effects[i].EffectAura = SPELL_AURA_PROC_TRIGGER_SPELL;
            effects[i].EffectTriggerSpell = 64343;
            effects[i].ImplicitTarget_0 = TARGET_SELF;
            AddSpellEffectEntry(&effects[i]);
        }
    }
}

TEST(MageScripts_ImpactSpreadsPyroblastIgniteAndCombustionAlwaysAndLivingBombToTwoEnemies)
{
    // Pyroblast, Pyroblast!, Ignite and Combustion always, and the count of Living Bombs stays as it is.
    int32 bombs = 0;
    for (uint32 spellId : { 11366u, 92315u, 12654u, 83853u })
    {
        CHECK(Mage::ImpactSpreads(spellId, bombs));
        CHECK_EQ(bombs, int32(0));
    }

    // Living Bomb at the first two enemies, each counted; not at a third, and the count stays at two.
    CHECK(Mage::ImpactSpreads(44457, bombs));
    CHECK_EQ(bombs, int32(1));
    CHECK(Mage::ImpactSpreads(44457, bombs));
    CHECK_EQ(bombs, int32(2));
    CHECK(!Mage::ImpactSpreads(44457, bombs));
    CHECK_EQ(bombs, int32(2));
    CHECK(Mage::ImpactSpreads(11366, bombs));
    CHECK_EQ(bombs, int32(2));

    // Not Flamestrike's DoT (2120), Living Bomb's explosion (44461) or Frostfire Bolt (44614), and none of them counts.
    int32 none = 0;
    for (uint32 spellId : { 2120u, 44461u, 44614u })
    {
        CHECK(!Mage::ImpactSpreads(spellId, none));
    }
    CHECK_EQ(none, int32(0));
}

TEST(MageScripts_ImpactClearsFireBlastsCooldownWhenItsProcTriggerEffectProcs)
{
    AddImpactEffectRows();
    SpellHandlerRegistry registry;
    RegisterMageScripts(registry);
    OneProcBody(registry, IMPACT_IDS);

    // A player whose Fire Blast (2136) is on cooldown; what his cooldown sink is told is kept.
    WorldSession session(1, "impact", nullptr, nullptr, SEC_PLAYER, EXPANSION_CATA, 0, LOCALE_enUS, BigNumber());
    SessionPlayer mage(session);
    static std::vector<uint32> s_cleared;
    s_cleared.clear();
    CooldownSinks sinks;
    sinks.cleared = [](CooldownsClearedFact const& fact)
    {
        s_cleared.insert(s_cleared.end(), fact.spellIds.begin(), fact.spellIds.end());
    };
    mage.SetCooldownSinks(sinks);
    int64 const now = WorldClock::NowUnixMs();
    mage.Casting().GetSpellCooldownMgr().AddSpellCooldown(2136, 0, now + 8 * 1000);
    CHECK(mage.Casting().GetSpellCooldownMgr().HasSpellCooldown(2136, now));

    // An effect other than the proc-trigger one goes on to its handler and leaves the cooldown.
    HolderStorage storage;
    CHECK(Proc(registry, mage, 11103, EFFECT_INDEX_1, EmptyHolder(storage), NULL, PROC_EX_NORMAL_HIT, 0).IsContinue());
    CHECK(mage.Casting().GetSpellCooldownMgr().HasSpellCooldown(2136, now));
    CHECK(s_cleared.empty());

    // The proc-trigger effect of either rank clears the cooldown and tells the client, then casts the effect's trigger
    // spell, the Impact buff (64343), which the test's spell store does not hold: the proc fails there.
    for (uint32 spellId : IMPACT_IDS)
    {
        mage.Casting().GetSpellCooldownMgr().AddSpellCooldown(2136, 0, now + 8 * 1000);
        s_cleared.clear();
        SpellHandlerOutcome<SpellAuraProcResult> const proc =
            Proc(registry, mage, spellId, EFFECT_INDEX_0, EmptyHolder(storage), NULL, PROC_EX_NORMAL_HIT, 0);
        CHECK(proc.IsReturn());
        CHECK_EQ(int(proc.GetValue()), int(SPELL_AURA_PROC_FAILED));
        CHECK(!mage.Casting().GetSpellCooldownMgr().HasSpellCooldown(2136, now));
        CHECK_EQ(s_cleared.size(), std::size_t(1));
        CHECK(!s_cleared.empty() && s_cleared[0] == 2136);
    }
}

TEST(MageScripts_ImpactRollsOnlyFromSpellsThatDealDamage)
{
    AddDamageCheckRows();
    SpellHandlerRegistry registry;
    RegisterMageScripts(registry);
    BareCreature owner;
    HolderStorage storage;
    SpellAuraHolder& holder = EmptyHolder(storage);
    SpellRowStorage impactRow;
    SpellRowStorage eventRow;

    for (uint32 impact : IMPACT_IDS)
    {
        CHECK(registry.Find<CheckProcHook>(impact) != NULL);

        // The spells that deal damage, Living Bomb's cast among them, go on to the other checks.
        for (uint32 spellId : { ROW_DIRECT_DAMAGE, ROW_PERIODIC_DAMAGE_WITH_DUMMY })
        {
            CheckProcContext ctx(owner, NULL, SpellRow(impactRow, impact), AuraHandle(holder), &SpellRow(eventRow, spellId),
                                 0x10000, PROC_EX_NORMAL_HIT, 0);
            CHECK(registry.Dispatch<CheckProcHook>(impact, ctx).IsContinue());
        }

        // A hit that deals none (Slow, Polymorph, Counterspell, Deep Freeze) is refused.
        for (uint32 spellId : { ROW_SLOW_AURAS, ROW_CONFUSE, ROW_INTERRUPT, ROW_STUN })
        {
            CheckProcContext ctx(owner, NULL, SpellRow(impactRow, impact), AuraHandle(holder), &SpellRow(eventRow, spellId),
                                 0x10000, PROC_EX_NORMAL_HIT, 0);
            SpellHandlerOutcome<bool> const outcome = registry.Dispatch<CheckProcHook>(impact, ctx);
            CHECK(outcome.IsReturn());
            CHECK(!outcome.GetValue());
        }

        // An event with no spell goes on.
        CheckProcContext melee(owner, NULL, SpellRow(impactRow, impact), AuraHandle(holder), NULL, 0x10000,
                               PROC_EX_NORMAL_HIT, 0);
        CHECK(registry.Dispatch<CheckProcHook>(impact, melee).IsContinue());
    }
}

TEST(MageScripts_ImpactsSpreadEndsItsEffectAndCountsTheLivingBombsOverTheCast)
{
    SpellHandlerRegistry registry;
    RegisterMageScripts(registry);
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    for (uint32 spellId : IMPACT_SPREAD_IDS)
    {
        CHECK(registry.Find<DummyEffectHook>(spellId) != NULL);
        CHECK(game.Find<DummyEffectHook>(spellId) == registry.Find<DummyEffectHook>(spellId));
    }
    CHECK_EQ(registry.CountAt(DummyEffectHook::Key),
             sizeof(COMBUSTION_IDS) / sizeof(uint32) + sizeof(IMPACT_SPREAD_IDS) / sizeof(uint32) +
                 sizeof(ORB_DUMMY_EFFECT_IDS) / sizeof(uint32) + sizeof(IMAGE_DUMMY_EFFECT_IDS) / sizeof(uint32) +
                 sizeof(RITUAL_OF_REFRESHMENT_IDS) / sizeof(uint32) + sizeof(CASTS_DUMMY_IDS) / sizeof(uint32));
    CHECK_EQ(game.CountAt(DummyEffectHook::Key),
             SpellHandlerGolden::RowsWithClassScripts(registry, DummyEffectHook::Key));

    BareCreature caster;
    BareCreature stunned;
    BareCreature beside;
    SpellRowStorage row;
    SpellEntry const& spell = SpellRow(row, 12355);
    int32 value = 0;
    int32 word = 0;

    // The stun's effect, the stunned target itself, a cast with no unit target and an effect with none: the script
    // ends the effect and counts nothing.
    DummyEffectContext stun(caster, &stunned, NULL, NULL, spell, EFFECT_INDEX_0, value, ObjectGuid(), &stunned, word);
    CHECK(registry.Dispatch<DummyEffectHook>(12355, stun).IsReturn());
    DummyEffectContext self(caster, &stunned, NULL, NULL, spell, EFFECT_INDEX_1, value, ObjectGuid(), &stunned, word);
    CHECK(registry.Dispatch<DummyEffectHook>(12355, self).IsReturn());
    DummyEffectContext noCastTarget(caster, &beside, NULL, NULL, spell, EFFECT_INDEX_1, value, ObjectGuid(), NULL, word);
    CHECK(registry.Dispatch<DummyEffectHook>(12355, noCastTarget).IsReturn());
    DummyEffectContext noTarget(caster, NULL, NULL, NULL, spell, EFFECT_INDEX_1, value, ObjectGuid(), &stunned, word);
    CHECK(registry.Dispatch<DummyEffectHook>(12355, noTarget).IsReturn());
    CHECK_EQ(word, int32(0));

    // An enemy under a confuse or a fear aura is left alone: nothing is tried, so nothing counts.
    BareCreature confused;
    confused.MarkAuraType(SPELL_AURA_MOD_CONFUSE);
    BareCreature feared;
    feared.MarkAuraType(SPELL_AURA_MOD_FEAR);
    for (BareCreature* skipped : { &confused, &feared })
    {
        DummyEffectContext ctx(caster, skipped, NULL, NULL, spell, EFFECT_INDEX_1, value, ObjectGuid(), &stunned, word);
        CHECK(registry.Dispatch<DummyEffectHook>(12355, ctx).IsReturn());
    }
    CHECK_EQ(word, int32(0));

    // Three enemies beside a stunned target that holds nothing of the caster's: nothing is copied, but Living Bomb is
    // tried at the first two and counts there, not at the third, the cast's word holding the count across its targets.
    BareCreature second;
    BareCreature third;
    for (BareCreature* enemy : { &beside, &second, &third })
    {
        DummyEffectContext ctx(caster, enemy, NULL, NULL, spell, EFFECT_INDEX_1, value, ObjectGuid(), &stunned, word);
        CHECK(registry.Dispatch<DummyEffectHook>(12355, ctx).IsReturn());
        CHECK(enemy->Auras().GetSpellAuraHolderMap().empty());
    }
    CHECK_EQ(word, int32(2));

    // Another cast: the stunned target holds the caster's Pyroblast, and the enemy beside it already holds his own. The
    // copy is refused, and the enemy keeps the one holder it had; Living Bomb is tried and counts in this cast's word.
    int32 nextWord = 0;
    HolderStorage stunnedPyroblast;
    HolderStorage besidePyroblast;
    SpellAuraHolder& theirs = EmptyHolder(besidePyroblast);
    stunned.HoldAura(11366, EmptyHolder(stunnedPyroblast));
    beside.HoldAura(11366, theirs);
    DummyEffectContext atBeside(caster, &beside, NULL, NULL, spell, EFFECT_INDEX_1, value, ObjectGuid(), &stunned,
                                nextWord);
    CHECK(registry.Dispatch<DummyEffectHook>(12355, atBeside).IsReturn());
    CHECK(beside.Auras().GetSpellAuraHolder(11366) == &theirs);
    CHECK_EQ(beside.Auras().GetSpellAuraHolderMap().size(), std::size_t(1));
    CHECK_EQ(nextWord, int32(1));
    CHECK_EQ(word, int32(2));
    CHECK_EQ(value, int32(0));
}
