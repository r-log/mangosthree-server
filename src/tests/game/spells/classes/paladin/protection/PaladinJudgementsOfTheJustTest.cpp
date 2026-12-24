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

/// Tests of spells/classes/paladin/protection/JudgementsOfTheJust.cpp: the four rows it registers (a check-proc and an
/// on-proc row on each of the two ranks, one body each), in the game's table and the golden too; what the check
/// answers for the Judgement's hit, for the other spells and for the events of a Judgement that are no landed hit; and
/// what the on-proc row answers for each effect of the aura. The slow itself, once for a landed Judgement and none for
/// a missed one, is scenario 2178's: a cast needs a map.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "spells/classes/paladin/protection/JudgementsOfTheJust.h"
#include "spells/SpellCooldownMgr.h"
#include "spells/data/SpellMgr.h"
#include "game/spells/classes/paladin/PaladinTestHelpers.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/OnProcHook.h"

#include <cstddef>
#include <utility>

using namespace PaladinTests;

namespace
{
    // The two ranks of Judgements of the Just (Spell.dbc) and the slow the talent casts.
    uint32 const RANKS[] = { 53695, 53696 };
    uint32 const kSlow = 68055;

    // The check row's answer for `rank` to an event of `procSpell` with `procEx`: true when it keeps the holder.
    bool Keeps(SpellHandlerRegistry& registry, uint32 rank, Unit const& owner, Unit const* victim, uint32 procSpell,
               uint32 procEx)
    {
        SpellRowStorage rankStorage;
        SpellRowStorage spellStorage;
        HolderStorage holderStorage;
        SpellEntry const& rankRow = SpellRow(rankStorage, rank);
        SpellEntry const& proc = SpellRow(spellStorage, procSpell);
        CheckProcContext ctx(owner, victim, rankRow, AuraHandle(EmptyHolder(holderStorage)), &proc,
                             PROC_FLAG_SUCCESSFUL_MELEE_SPELL_HIT, procEx, 0);
        SpellHandlerOutcome<bool> const outcome = registry.Dispatch<CheckProcHook>(rank, ctx);
        return outcome.IsReturn() && outcome.GetValue();
    }

    // The on-proc row's answer for `rank` at the aura's effect `eff`: 0 when it fails the proc, 1 when it goes on to
    // cast the slow, -1 for any other outcome. The unit tests' spell store lacks 68055, so the cast lands nothing.
    int ProcAnswer(SpellHandlerRegistry& registry, uint32 rank, BareCreature& owner, BareCreature* victim,
                   SpellEffectIndex eff)
    {
        SpellRowStorage auraStorage;
        SpellRowStorage procStorage;
        SpellEntry const& aura = SpellRow(auraStorage, rank);
        SpellEntry const& procSpell = SpellRow(procStorage, JUDGEMENT);
        HolderStorage holderStorage;
        SpellCooldownMgr cooldowns;
        OnProcContext ctx(owner, victim, aura, eff, AuraHandle(EmptyHolder(holderStorage)), &procSpell,
                          PROC_FLAG_SUCCESSFUL_MELEE_SPELL_HIT, PROC_EX_NORMAL_HIT, 0, 0, ObjectGuid(), 0, NULL,
                          cooldowns);
        SpellHandlerOutcome<SpellAuraProcResult> outcome = registry.Dispatch<OnProcHook>(rank, ctx);
        if (!outcome.IsReturn())
        {
            return -1;
        }
        return outcome.GetValue() == SPELL_AURA_PROC_FAILED ? 0 : outcome.GetValue() == SPELL_AURA_PROC_OK ? 1 : -1;
    }
}

TEST(PaladinJudgementsOfTheJust_TheFileHoldsItsFourRowsInTheGameAndTheGolden)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Paladin::RegisterJudgementsOfTheJust(registry), uint32(4));
    CHECK_EQ(registry.Count(), std::size_t(4));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(CheckProcHook::Key), std::size_t(2));
    CHECK_EQ(registry.CountAt(OnProcHook::Key), std::size_t(2));

    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    for (uint32 rank : RANKS)
    {
        CHECK(registry.Find<CheckProcHook>(rank) != NULL);
        CHECK(registry.Find<OnProcHook>(rank) != NULL);
        CHECK(registry.Find<CheckProcHook>(rank) == registry.Find<CheckProcHook>(RANKS[0]));
        CHECK(registry.Find<OnProcHook>(rank) == registry.Find<OnProcHook>(RANKS[0]));
        CHECK(game.Find<CheckProcHook>(rank) == registry.Find<CheckProcHook>(rank));
        CHECK(game.Find<OnProcHook>(rank) == registry.Find<OnProcHook>(rank));
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(CheckProcHook::Key), rank)));
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(OnProcHook::Key), rank)));
    }

    // The slow the talent casts holds no row of its own.
    CHECK(registry.Find<CheckProcHook>(kSlow) == NULL);
    CHECK(registry.Find<OnProcHook>(kSlow) == NULL);
}

TEST(PaladinJudgementsOfTheJust_OnlyTheJudgementsLandedHitProcs)
{
    // Judgement with a normal hit, a critical hit and both
    CHECK(Paladin::JudgementsOfTheJustProcs(JUDGEMENT, PROC_EX_NORMAL_HIT));
    CHECK(Paladin::JudgementsOfTheJustProcs(JUDGEMENT, PROC_EX_CRITICAL_HIT));
    CHECK(Paladin::JudgementsOfTheJustProcs(JUDGEMENT, PROC_EX_NORMAL_HIT | PROC_EX_BLOCK));

    // Judgement with no landed hit: the cast end, a miss, a dodge and nothing
    CHECK(!Paladin::JudgementsOfTheJustProcs(JUDGEMENT, PROC_EX_CAST_END));
    CHECK(!Paladin::JudgementsOfTheJustProcs(JUDGEMENT, PROC_EX_MISS));
    CHECK(!Paladin::JudgementsOfTheJustProcs(JUDGEMENT, PROC_EX_DODGE));
    CHECK(!Paladin::JudgementsOfTheJustProcs(JUDGEMENT, 0));

    // the judgements of the seals (Righteousness' 20187, Truth's 31804, Justice's and Insight's 54158), Censure,
    // Crusader Strike, the slow itself, a swing (no spell) and an id none holds, each with a landed hit
    for (uint32 spell : { 20187u, 31804u, 54158u, 31803u, 35395u, 68055u, 0u, 1u })
    {
        CHECK(!Paladin::JudgementsOfTheJustProcs(spell, PROC_EX_NORMAL_HIT));
        CHECK(!Paladin::JudgementsOfTheJustProcs(spell, PROC_EX_CRITICAL_HIT));
    }
}

TEST(PaladinJudgementsOfTheJust_TheCheckRowKeepsTheLandedJudgementAndNoOtherEvent)
{
    SpellHandlerRegistry registry;
    Paladin::RegisterJudgementsOfTheJust(registry);
    BareCreature paladin;
    paladin.Be(50249, 2);
    BareCreature camel;
    camel.Be(50249, 3);

    for (uint32 rank : RANKS)
    {
        CHECK(Keeps(registry, rank, paladin, &camel, JUDGEMENT, PROC_EX_NORMAL_HIT));
        CHECK(Keeps(registry, rank, paladin, &camel, JUDGEMENT, PROC_EX_CRITICAL_HIT));

        // the cast end, a dodge and a miss of the Judgement itself
        CHECK(!Keeps(registry, rank, paladin, &camel, JUDGEMENT, PROC_EX_CAST_END));
        CHECK(!Keeps(registry, rank, paladin, &camel, JUDGEMENT, PROC_EX_DODGE));
        CHECK(!Keeps(registry, rank, paladin, &camel, JUDGEMENT, PROC_EX_MISS));

        // the seal's judgement, which a Judgement casts, with a landed hit
        for (uint32 spell : { 20187u, 31804u, 54158u })
        {
            CHECK(!Keeps(registry, rank, paladin, &camel, spell, PROC_EX_NORMAL_HIT));
        }
    }
}

TEST(PaladinJudgementsOfTheJust_TheProcRowCastsTheSlowForTheFirstEffectAndFailsTheRest)
{
    SpellHandlerRegistry registry;
    Paladin::RegisterJudgementsOfTheJust(registry);
    BareCreature paladin;
    paladin.Be(50249, 2);
    BareCreature camel;
    camel.Be(50249, 3);

    for (uint32 rank : RANKS)
    {
        // the first effect goes on to the slow
        CHECK_EQ(ProcAnswer(registry, rank, paladin, &camel, EFFECT_INDEX_0), 1);

        // the second effect, which only lengthens the seals' judgements, never procs; and the first with no victim
        // casts nothing
        CHECK_EQ(ProcAnswer(registry, rank, paladin, &camel, EFFECT_INDEX_1), 0);
        CHECK_EQ(ProcAnswer(registry, rank, paladin, &camel, EFFECT_INDEX_2), 0);
        CHECK_EQ(ProcAnswer(registry, rank, paladin, NULL, EFFECT_INDEX_0), 0);
    }
    CHECK(camel.Auras().GetSpellAuraHolderMap().empty());
}
