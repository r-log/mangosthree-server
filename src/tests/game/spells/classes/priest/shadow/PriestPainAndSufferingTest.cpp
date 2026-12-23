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

/// Tests of priest/shadow/PainAndSuffering.cpp: the one dummy-effect row it registers on Pain and Suffering's script
/// spell (47948), in the game's table too and on no other spell, and what it does: nothing and the effect ended with no
/// target or no Shadow Word: Pain of the caster's on the target, and the caster's own holder of 589 put back to its
/// whole current duration. The holders are made through their constructor from rows of the test's own put into the
/// spell store for the one test that reads them and taken out again. The script runs on bare Creatures (update fields
/// allocated; no world, map, template or AI). Scenario 1236 records the refresh in play.

#include "support/TestHarness.h"
#include "spells/classes/priest/shadow/PainAndSuffering.h"
#include "spells/hooks/DummyEffectHook.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/auras/SpellAuras.h"
#include "spells/pipeline/SpellRules.h"
#include "game/spells/classes/priest/PriestTestHelpers.h"

#include <cstddef>

using namespace PriestTests;

namespace
{
    uint32 const PAIN_AND_SUFFERING = 47948;
    uint32 const SHADOW_WORD_PAIN = 589;
    uint32 const SHADOW_WORD_PAIN_CREATURES = 27605;

    StoredSpell s_pain;
    StoredSpell s_creaturesPain;

    // The row's effect for `caster` at `target`.
    SpellHandlerOutcome<void> Effect(SpellHandlerRegistry const& registry, Unit& caster, Unit* target)
    {
        SpellRowStorage row;
        int32 value = 5;
        int32 word = 0;
        DummyEffectContext ctx(caster, target, NULL, NULL, SpellRow(row, PAIN_AND_SUFFERING), EFFECT_INDEX_0, value,
                               ObjectGuid(), target, word);
        return registry.Dispatch<DummyEffectHook>(PAIN_AND_SUFFERING, ctx);
    }

    // Gives the stored spell `spellId` a duration of its own of 18000 ms (not the row's 15000 ms), so that a
    // Refresh, which reckons the spell's duration again, answers 18000 where ResetDuration keeps the holder's 15000.
    SpellDurationEntry s_duration[2];

    void GiveDuration(StoredSpell& spell, uint32 spellId, SpellDurationEntry& duration)
    {
        duration.ID = spellId;
        duration.Duration[0] = 18000;
        duration.Duration[1] = 0;
        duration.Duration[2] = 18000;
        sSpellDurationStore.SetEntry(spellId, &duration);
        spell.row.Entry().DurationIndex = spellId;
    }

    void ForgetDuration(StoredSpell& spell, uint32 spellId)
    {
        sSpellDurationStore.SetEntry(spellId, NULL);
        spell.row.Entry().DurationIndex = 0;
    }

    // A holder of `spellId` that `caster` cast on `target`, 15 s whole and `left` ms left, in the target's holder map.
    SpellAuraHolder* PainHolder(uint32 spellId, BareCreature& caster, BareCreature& target, int32 left)
    {
        SpellAuraHolder* holder = new SpellAuraHolder(sSpellStore.LookupEntry(spellId), &target, &caster, NULL, NULL);
        holder->SetAuraMaxDuration(15000);
        holder->SetAuraDuration(left);
        target.HoldAura(spellId, *holder);
        return holder;
    }
}

TEST(PriestPainAndSuffering_TheFileHoldsOneDummyEffectRowOnTheScriptSpellInTheGameToo)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Priest::RegisterPainAndSuffering(registry), uint32(1));
    CHECK_EQ(registry.Count(), std::size_t(1));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(DummyEffectHook::Key), std::size_t(1));
    CHECK(registry.Find<DummyEffectHook>(PAIN_AND_SUFFERING) != NULL);
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(game.Find<DummyEffectHook>(PAIN_AND_SUFFERING) == registry.Find<DummyEffectHook>(PAIN_AND_SUFFERING));

    // The passive talent (47581) and Shadow Word: Pain hold no dummy-effect row.
    for (uint32 spellId : { 47581u, SHADOW_WORD_PAIN, SHADOW_WORD_PAIN_CREATURES })
    {
        CHECK(registry.Find<DummyEffectHook>(spellId) == NULL);
    }
}

TEST(PriestPainAndSuffering_NoTargetOrNoPainOfTheCastersEndsTheEffectAndChangesNothing)
{
    SpellHandlerRegistry registry;
    Priest::RegisterPainAndSuffering(registry);
    s_pain.Store(SHADOW_WORD_PAIN, 0, 0, 0);
    BareCreature priest;
    BareCreature target;
    BareCreature other;
    // Its own guid: two bare creatures share the empty one, and the caster's holder lookup by guid would take
    // the other's Shadow Word: Pain for his.
    priest.SetGuidValue(OBJECT_FIELD_GUID, ObjectGuid(HIGHGUID_UNIT, 50249u, 1u));
    other.SetGuidValue(OBJECT_FIELD_GUID, ObjectGuid(HIGHGUID_UNIT, 50249u, 2u));

    CHECK(Effect(registry, priest, NULL).IsReturn());
    CHECK(Effect(registry, priest, &target).IsReturn());

    // Another caster's Shadow Word: Pain on the target is not the caster's: its time stays.
    SpellAuraHolder* foreign = PainHolder(SHADOW_WORD_PAIN, other, target, 4000);
    CHECK(Effect(registry, priest, &target).IsReturn());
    CHECK_EQ(foreign->GetAuraDuration(), int32(4000));
    target.Auras().GetSpellAuraHolderMap().clear();
    delete foreign;
    s_pain.Forget(SHADOW_WORD_PAIN);
}

TEST(PriestPainAndSuffering_TheCastersShadowWordPainTakesItsWholeCurrentDurationAgain)
{
    SpellHandlerRegistry registry;
    Priest::RegisterPainAndSuffering(registry);
    s_pain.Store(SHADOW_WORD_PAIN, 0, 0, 0);
    s_creaturesPain.Store(SHADOW_WORD_PAIN_CREATURES, 0, 0, 0);
    GiveDuration(s_pain, SHADOW_WORD_PAIN, s_duration[0]);
    GiveDuration(s_creaturesPain, SHADOW_WORD_PAIN_CREATURES, s_duration[1]);
    {
        BareCreature priest;
        BareCreature target;
        SpellAuraHolder* own = PainHolder(SHADOW_WORD_PAIN, priest, target, 4000);
        CHECK_EQ(own->GetAuraDuration(), int32(4000));
        CHECK(Effect(registry, priest, &target).IsReturn());
        CHECK_EQ(own->GetAuraDuration(), int32(15000));
        CHECK_EQ(own->GetAuraMaxDuration(), int32(15000));
        // The spell's own duration is 18000: only ResetDuration answers the holder's 15000.
        CHECK_EQ(CalculateSpellDuration(sSpellStore.LookupEntry(SHADOW_WORD_PAIN), &priest), int32(18000));

        target.Auras().GetSpellAuraHolderMap().clear();
        delete own;
    }
    {
        // The creatures' Shadow Word: Pain (27605) is the second the row tries.
        BareCreature priest;
        BareCreature target;
        SpellAuraHolder* creatures = PainHolder(SHADOW_WORD_PAIN_CREATURES, priest, target, 2500);
        CHECK(Effect(registry, priest, &target).IsReturn());
        CHECK_EQ(creatures->GetAuraDuration(), int32(15000));
        target.Auras().GetSpellAuraHolderMap().clear();
        delete creatures;
    }
    ForgetDuration(s_pain, SHADOW_WORD_PAIN);
    ForgetDuration(s_creaturesPain, SHADOW_WORD_PAIN_CREATURES);
    s_pain.Forget(SHADOW_WORD_PAIN);
    s_creaturesPain.Forget(SHADOW_WORD_PAIN_CREATURES);
}
