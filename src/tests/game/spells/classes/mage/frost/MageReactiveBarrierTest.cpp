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

/// Tests of the mage's Reactive Barrier, the script of spells/classes/mage/frost/ReactiveBarrier.cpp:
/// its leaves and its rows at the hooks it registers them on, as the client's data holds the spells
/// they name.

#include "support/TestHarness.h"
#include "spells/classes/mage/Mage.h"
#include "spells/classes/mage/frost/ReactiveBarrier.h"
#include "spells/data/SpellMgr.h"
#include "game/spells/classes/mage/MageTestHelpers.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/SpellCooldownMgr.h"
#include "entities/unit/UnitAuras.h"
#include "Utilities/WorldClock.h"

#include <cstddef>

using namespace MageTests;

namespace
{
    // Reactive Barrier's two ranks as the client's data holds them, effect 0 a proc-trigger aura of 18350, put into
    // the effect store once for the rest of the run; no other test uses these ids.
    void AddReactiveBarrierRows()
    {
        static SpellEffectEntry effects[sizeof(REACTIVE_BARRIER_IDS) / sizeof(REACTIVE_BARRIER_IDS[0])];
        static bool added = false;
        if (added)
        {
            return;
        }
        added = true;
        for (std::size_t i = 0; i < sizeof(REACTIVE_BARRIER_IDS) / sizeof(REACTIVE_BARRIER_IDS[0]); ++i)
        {
            effects[i] = SpellEffectEntry();
            effects[i].SpellID = REACTIVE_BARRIER_IDS[i];
            effects[i].EffectIndex = EFFECT_INDEX_0;
            effects[i].Effect = SPELL_EFFECT_APPLY_AURA;
            effects[i].EffectAura = SPELL_AURA_PROC_TRIGGER_SPELL;
            effects[i].EffectTriggerSpell = 18350;
            effects[i].ImplicitTarget_0 = TARGET_SELF;
            AddSpellEffectEntry(&effects[i]);
        }
    }

    // A Reactive Barrier proc on `owner`, at effect `eff`, for a taken melee hit of `damage`, with `cooldowns` as the
    // owner's cooldown store.
    SpellHandlerOutcome<SpellAuraProcResult> ReactiveProc(SpellHandlerRegistry const& registry, Unit& owner,
                                                          SpellEffectIndex eff, uint32 damage,
                                                          SpellCooldownMgr& cooldowns)
    {
        SpellRowStorage row;
        HolderStorage storage;
        OnProcContext ctx(owner, NULL, SpellRow(row, 86304), eff, AuraHandle(EmptyHolder(storage)), NULL, 0x8,
                          PROC_EX_NORMAL_HIT, damage, 0, ObjectGuid(), 0, NULL, cooldowns);
        return registry.Dispatch<OnProcHook>(86304, ctx);
    }

    // What Reactive Barrier's check answers for `owner`: a taken melee hit of `damage`, `absorbed` of it taken by his
    // absorbs, of the kind `procEx`.
    SpellHandlerOutcome<bool> ReactiveCheck(SpellHandlerRegistry const& registry, Unit const& owner, uint32 damage,
                                            uint32 absorbed, uint32 procEx)
    {
        SpellRowStorage row;
        HolderStorage storage;
        CheckProcContext ctx(owner, NULL, SpellRow(row, 86303), AuraHandle(EmptyHolder(storage)), NULL, 0x8, procEx,
                             damage, absorbed);
        return registry.Dispatch<CheckProcHook>(86303, ctx);
    }
}

TEST(MageScripts_ReactiveBarrierAnswersAHitThatLeavesTheMageAliveBelowHalfHealth)
{
    // The talent's text: "upon taking damage that lowers the caster's life below 50%". The health after the hit
    // decides, not a crossing.
    CHECK(Mage::ReactiveBarrierTriggers(50000, 100000, 1));
    CHECK(Mage::ReactiveBarrierTriggers(100000, 100000, 60000));
    CHECK(Mage::ReactiveBarrierTriggers(49000, 100000, 1000));
    CHECK(!Mage::ReactiveBarrierTriggers(51000, 100000, 1000));
    CHECK(!Mage::ReactiveBarrierTriggers(100000, 100000, 1));
    CHECK(!Mage::ReactiveBarrierTriggers(50000, 100000, 0));

    // A hit an absorb took whole (0) answers while the mage is below half, and only then.
    CHECK(Mage::ReactiveBarrierTriggers(49999, 100000, 0));
    CHECK(!Mage::ReactiveBarrierTriggers(50000, 100000, 0));

    // A killing blow never answers: the barrier could not save him.
    CHECK(!Mage::ReactiveBarrierTriggers(100000, 100000, 100000));
    CHECK(!Mage::ReactiveBarrierTriggers(30000, 100000, 30000));
    CHECK(!Mage::ReactiveBarrierTriggers(30000, 100000, 45000));
    CHECK(Mage::ReactiveBarrierTriggers(30000, 100000, 29999));
    CHECK(!Mage::ReactiveBarrierTriggers(0, 100000, 0));

    // An odd maximum: below half is twice the health after the hit below it.
    CHECK(Mage::ReactiveBarrierTriggers(50001, 100001, 1));
    CHECK(!Mage::ReactiveBarrierTriggers(50002, 100001, 1));
}

TEST(MageScripts_ReactiveBarrierCastsTheFreeBarrierOnlyOffCooldownForAHitThatAnswers)
{
    AddReactiveBarrierRows();
    SpellHandlerRegistry registry;
    RegisterMageScripts(registry);
    CheckRowsInTheGame<CheckProcHook>(registry, REACTIVE_BARRIER_IDS);
    CHECK(registry.Find<OnProcHook>(86303) == registry.Find<OnProcHook>(86304));
    BareCreature mage;
    mage.SetMaxHealth(1000);
    SpellCooldownMgr cooldowns;

    // An effect of no proc-trigger aura is left to its own handler.
    mage.SetHealth(600);
    CHECK(ReactiveProc(registry, mage, EFFECT_INDEX_1, 200, cooldowns).IsContinue());

    // A hit that leaves him at half or above, and a killing blow, are refused.
    mage.SetHealth(1000);
    SpellHandlerOutcome<SpellAuraProcResult> above = ReactiveProc(registry, mage, EFFECT_INDEX_0, 400, cooldowns);
    CHECK(above.IsReturn());
    CHECK_EQ(int(above.GetValue()), int(SPELL_AURA_PROC_FAILED));
    mage.SetHealth(300);
    SpellHandlerOutcome<SpellAuraProcResult> killing = ReactiveProc(registry, mage, EFFECT_INDEX_0, 300, cooldowns);
    CHECK(killing.IsReturn());
    CHECK_EQ(int(killing.GetValue()), int(SPELL_AURA_PROC_FAILED));

    // A hit that leaves him below half while Ice Barrier (11426) is on cooldown is refused.
    mage.SetHealth(600);
    cooldowns.AddSpellCooldown(11426, 0, WorldClock::NowUnixMs() + 30 * 1000);
    SpellHandlerOutcome<SpellAuraProcResult> cooling = ReactiveProc(registry, mage, EFFECT_INDEX_0, 200, cooldowns);
    CHECK(cooling.IsReturn());
    CHECK_EQ(int(cooling.GetValue()), int(SPELL_AURA_PROC_FAILED));

    // Off cooldown the hit goes on to the casts of the free buff (86347) and Ice Barrier, which the test's spell store
    // lacks: FAILED, nothing cast and no buff left on him.
    SpellCooldownMgr ready;
    CHECK(sSpellStore.LookupEntry(86347) == NULL);
    CHECK(sSpellStore.LookupEntry(11426) == NULL);
    SpellHandlerOutcome<SpellAuraProcResult> answered = ReactiveProc(registry, mage, EFFECT_INDEX_0, 200, ready);
    CHECK(answered.IsReturn());
    CHECK_EQ(int(answered.GetValue()), int(SPELL_AURA_PROC_FAILED));
    CHECK(!mage.Auras().HasAura(86347));
    CHECK(!mage.Auras().HasAura(11426));
}

TEST(MageScripts_ReactiveBarrierKeepsAHitAnAbsorbTookWholeWhileTheMageIsBelowHalf)
{
    SpellHandlerRegistry registry;
    RegisterMageScripts(registry);
    BareCreature mage;
    mage.SetMaxHealth(1000);

    // Below half, a normal or a critical hit with no damage and some absorbed is kept, past the engine's check.
    mage.SetHealth(400);
    SpellHandlerOutcome<bool> kept = ReactiveCheck(registry, mage, 0, 750, PROC_EX_NORMAL_HIT | PROC_EX_ABSORB);
    CHECK(kept.IsReturn());
    CHECK(kept.GetValue());
    kept = ReactiveCheck(registry, mage, 0, 750, PROC_EX_CRITICAL_HIT);
    CHECK(kept.IsReturn());
    CHECK(kept.GetValue());

    // Every other event is the engine's: a hit with damage, with or without an absorb, a hit of nothing with nothing
    // absorbed, a miss, and a whole absorb while he is at half or above.
    CHECK(ReactiveCheck(registry, mage, 300, 0, PROC_EX_NORMAL_HIT).IsContinue());
    CHECK(ReactiveCheck(registry, mage, 300, 450, PROC_EX_NORMAL_HIT | PROC_EX_ABSORB).IsContinue());
    CHECK(ReactiveCheck(registry, mage, 0, 0, PROC_EX_NORMAL_HIT).IsContinue());
    CHECK(ReactiveCheck(registry, mage, 0, 750, PROC_EX_MISS).IsContinue());
    mage.SetHealth(500);
    CHECK(ReactiveCheck(registry, mage, 0, 750, PROC_EX_NORMAL_HIT | PROC_EX_ABSORB).IsContinue());
}
