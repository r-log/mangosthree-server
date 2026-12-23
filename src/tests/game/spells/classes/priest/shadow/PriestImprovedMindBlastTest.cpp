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

/// Tests of priest/shadow/ImprovedMindBlast.cpp: the one effect-value row it registers on Mind Blast (8092), in the
/// game's table too and on no other spell; the chance Priest::MindTraumaChance gives for each of the three ranks it
/// reads (15273, 15312, 15313: their effect 1, the values 33, 66 and 100 that the test stores) and 0 for each exit
/// (another effect, no target, a dead target, a caster out of Shadowform, a caster who holds no rank, a rank the store
/// lacks); and the exits of the body that cast nothing. The cast of Mind Trauma (48301) needs a map: scenario 1523
/// records it in play, at the third rank's certain chance and with the talent taken off. The
/// ranks are spell rows of the test's own put into the spell store by the test that reads them and taken out again.
/// The script runs on bare Creatures (update fields allocated; no world, map, template or AI).

#include "support/TestHarness.h"
#include "spells/classes/priest/shadow/ImprovedMindBlast.h"
#include "spells/hooks/EffectValueHook.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/auras/SpellAuras.h"
#include "game/spells/classes/priest/PriestTestHelpers.h"

#include <cstddef>

using namespace PriestTests;

namespace
{
    uint32 const MIND_BLAST = 8092;
    uint32 const IMPROVED_MIND_BLAST_RANKS[] = { 15273, 15312, 15313 };
    int32 const CHANCES[] = { 33, 66, 100 };

    StoredSpell s_ranks[3];

    // A bare creature that can die.
    class MortalCreature : public BareCreature
    {
        public:
            void Die()
            {
                m_deathState = DEAD;
            }
    };

    void StoreRanks()
    {
        for (int i = 0; i < 3; ++i)
        {
            s_ranks[i].Store(IMPROVED_MIND_BLAST_RANKS[i], 0, CHANCES[i], 0);
        }
    }

    void ForgetRanks()
    {
        for (uint32 rank : IMPROVED_MIND_BLAST_RANKS)
        {
            sSpellStore.SetEntry(rank, NULL);
        }
    }

    // Mind Blast's first or other effect for `caster` at `target`, dispatched at the effect-value hook.
    SpellHandlerOutcome<void> Effect(SpellHandlerRegistry const& registry, Unit& caster, Unit* target,
                                     SpellEffectIndex index)
    {
        SpellRowStorage row;
        int32 value = 1234;
        EffectValueContext ctx(caster, target, SpellRow(row, MIND_BLAST), index, value);
        SpellHandlerOutcome<void> outcome = registry.Dispatch<EffectValueHook>(MIND_BLAST, ctx);
        CHECK_EQ(value, int32(1234));
        return outcome;
    }
}

TEST(PriestImprovedMindBlast_TheFileHoldsOneEffectValueRowOnMindBlastInTheGameToo)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Priest::RegisterImprovedMindBlast(registry), uint32(1));
    CHECK_EQ(registry.Count(), std::size_t(1));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(EffectValueHook::Key), std::size_t(1));
    CHECK(registry.Find<EffectValueHook>(MIND_BLAST) != NULL);
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(game.Find<EffectValueHook>(MIND_BLAST) == registry.Find<EffectValueHook>(MIND_BLAST));

    // The talent's ranks and Mind Trauma hold no effect-value row.
    for (uint32 spellId : { 15273u, 15312u, 15313u, 48301u })
    {
        CHECK(registry.Find<EffectValueHook>(spellId) == NULL);
    }
}

TEST(PriestImprovedMindBlast_EachRankChancesItsEffectOneAtAFirstEffectOnALivingTargetInShadowform)
{
    // The values the test stores (33, 66, 100): the chance is the held rank's effect 1.
    StoreRanks();
    for (int i = 0; i < 3; ++i)
    {
        MortalCreature priest;
        MortalCreature target;
        HolderStorage rank;
        Hold(priest, IMPROVED_MIND_BLAST_RANKS[i], rank);
        priest.SetShapeshiftForm(FORM_SHADOW);
        CHECK_EQ(Priest::MindTraumaChance(priest, &target, EFFECT_INDEX_0), CHANCES[i]);
    }
    ForgetRanks();
}

TEST(PriestImprovedMindBlast_EachOtherExitHasNoChance)
{
    StoreRanks();
    {
        MortalCreature priest;
        MortalCreature target;
        HolderStorage rank;
        Hold(priest, IMPROVED_MIND_BLAST_RANKS[2], rank);
        priest.SetShapeshiftForm(FORM_SHADOW);
        CHECK_EQ(Priest::MindTraumaChance(priest, &target, EFFECT_INDEX_0), 100);

        // Another effect.
        CHECK_EQ(Priest::MindTraumaChance(priest, &target, EFFECT_INDEX_1), 0);
        CHECK_EQ(Priest::MindTraumaChance(priest, &target, EFFECT_INDEX_2), 0);

        // No target, and a dead one.
        CHECK_EQ(Priest::MindTraumaChance(priest, NULL, EFFECT_INDEX_0), 0);
        MortalCreature dead;
        dead.Die();
        CHECK_EQ(Priest::MindTraumaChance(priest, &dead, EFFECT_INDEX_0), 0);

        // Out of Shadowform.
        priest.SetShapeshiftForm(FORM_NONE);
        CHECK_EQ(Priest::MindTraumaChance(priest, &target, EFFECT_INDEX_0), 0);
    }

    // No rank, in Shadowform at a living target.
    {
        MortalCreature priest;
        MortalCreature target;
        priest.SetShapeshiftForm(FORM_SHADOW);
        CHECK_EQ(Priest::MindTraumaChance(priest, &target, EFFECT_INDEX_0), 0);
    }

    // A rank the spell store lacks.
    ForgetRanks();
    {
        MortalCreature priest;
        MortalCreature target;
        HolderStorage rank;
        Hold(priest, IMPROVED_MIND_BLAST_RANKS[2], rank);
        priest.SetShapeshiftForm(FORM_SHADOW);
        CHECK_EQ(Priest::MindTraumaChance(priest, &target, EFFECT_INDEX_0), 0);
    }
}

TEST(PriestImprovedMindBlast_AnythingButTheFirstEffectOnALivingTargetInShadowformWithARankCastsNothing)
{
    SpellHandlerRegistry registry;
    Priest::RegisterImprovedMindBlast(registry);
    StoreRanks();
    {
        MortalCreature priest;
        MortalCreature target;
        HolderStorage rank;
        Hold(priest, IMPROVED_MIND_BLAST_RANKS[2], rank);
        priest.SetShapeshiftForm(FORM_SHADOW);

        // Another effect: Continue and nothing cast, though everything else holds.
        CHECK(Effect(registry, priest, &target, EFFECT_INDEX_1).IsContinue());
        CHECK(Effect(registry, priest, &target, EFFECT_INDEX_2).IsContinue());

        // No target, and a dead one.
        CHECK(Effect(registry, priest, NULL, EFFECT_INDEX_0).IsContinue());
        MortalCreature dead;
        dead.Die();
        CHECK(Effect(registry, priest, &dead, EFFECT_INDEX_0).IsContinue());

        // Out of Shadowform.
        priest.SetShapeshiftForm(FORM_NONE);
        CHECK(Effect(registry, priest, &target, EFFECT_INDEX_0).IsContinue());
        CHECK(target.Auras().GetSpellAuraHolderMap().empty());
        CHECK(dead.Auras().GetSpellAuraHolderMap().empty());
    }

    // No rank: in Shadowform, at a living target, the row rolls nothing and casts nothing.
    {
        MortalCreature priest;
        MortalCreature target;
        priest.SetShapeshiftForm(FORM_SHADOW);
        CHECK(Effect(registry, priest, &target, EFFECT_INDEX_0).IsContinue());
        CHECK(target.Auras().GetSpellAuraHolderMap().empty());
    }

    // With the rank and the form, and 48301 not in the spell store, the cast ends at the store; the effect goes on
    // (Continue) and the value is as it was.
    {
        MortalCreature priest;
        MortalCreature target;
        HolderStorage rank;
        Hold(priest, IMPROVED_MIND_BLAST_RANKS[2], rank);
        priest.SetShapeshiftForm(FORM_SHADOW);
        CHECK(Effect(registry, priest, &target, EFFECT_INDEX_0).IsContinue());
        CHECK(target.Auras().GetSpellAuraHolderMap().empty());
    }
    ForgetRanks();
}
