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

/// Tests of spells/classes/paladin/holy/HolyJudgement.cpp: the five check-proc rows it registers (Enlightened
/// Judgements' 53556 and 53557, Judgements of the Pure's 53671, 53673 and 54151, one body), in the game's table too;
/// the leaf JudgementLanded for the Judgement and for the spells it must refuse (the seals' damage spells); what the row
/// answers for each event of a Judgement; and the two heals' no longer being seals. The heal and the haste in play are
/// scenario 2133's.

#include "support/TestHarness.h"
#include "spells/classes/paladin/holy/HolyJudgement.h"
#include "spells/data/SpellMgr.h"
#include "spells/data/tables/AuraRuleTables.h"
#include "spells/data/tables/ProcTables.h"
#include "spells/data/tables/StackingTables.h"
#include "game/spells/classes/paladin/PaladinTestHelpers.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/CheckProcHook.h"

#include <cstddef>

using namespace PaladinTests;

namespace
{
    uint32 const RANKS[] = { 53556, 53557, 53671, 53673, 54151 };

    bool Dispatches(SpellHandlerRegistry& registry, uint32 rank, Unit const& owner, Unit const* victim, uint32 spell,
                    uint32 procFlag, uint32 procEx)
    {
        SpellRowStorage rankStorage;
        SpellRowStorage spellStorage;
        HolderStorage holderStorage;
        SpellEntry const& rankRow = SpellRow(rankStorage, rank);
        SpellEntry const& proc = SpellRow(spellStorage, spell);
        CheckProcContext ctx(owner, victim, rankRow, AuraHandle(EmptyHolder(holderStorage)), &proc, procFlag, procEx, 0);
        SpellHandlerOutcome<bool> const outcome = registry.Dispatch<CheckProcHook>(rank, ctx);
        return outcome.IsReturn() && outcome.GetValue();
    }
}

TEST(PaladinHolyJudgement_TheFileHoldsItsFiveRowsInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Paladin::RegisterHolyJudgement(registry), uint32(5));
    CHECK_EQ(registry.Count(), std::size_t(5));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(CheckProcHook::Key), std::size_t(5));
    for (uint32 rank : RANKS)
    {
        CHECK(registry.Find<CheckProcHook>(rank) != NULL);
        CHECK(SpellHandlerRegistry::Game().Find<CheckProcHook>(rank) == registry.Find<CheckProcHook>(rank));
        CHECK(registry.Find<CheckProcHook>(rank) == registry.Find<CheckProcHook>(RANKS[0]));
    }

    // The spells the talents cast have no row of their own
    for (uint32 spell : { 87188u, 87189u, 53655u, 53656u, 53657u })
    {
        CHECK(SpellHandlerRegistry::Game().Find<CheckProcHook>(spell) == NULL);
    }
}

TEST(PaladinHolyJudgement_OnlyTheJudgementThatLandedAnswers)
{
    CHECK(Paladin::JudgementLanded(JUDGEMENT, true));
    CHECK(!Paladin::JudgementLanded(JUDGEMENT, false));

    // The seals' damage spells (Righteousness' and Insight's 54158, Truth's 31804, Righteousness' 20187), Censure
    // (31803), Crusader Strike (35395), Exorcism (879), Holy Shock (20473) and its heal (25914), and 0
    for (uint32 spell : { 54158u, 31804u, 20187u, 31803u, 35395u, 879u, 20473u, 25914u, 0u })
    {
        CHECK(!Paladin::JudgementLanded(spell, true));
        CHECK(!Paladin::JudgementLanded(spell, false));
    }
}

TEST(PaladinHolyJudgement_TheRowTakesTheJudgementsHitAndNoOtherEvent)
{
    SpellHandlerRegistry registry;
    Paladin::RegisterHolyJudgement(registry);
    BareCreature paladin;
    paladin.Be(50249, 2);
    BareCreature enemy;
    enemy.Be(50249, 3);
    uint32 const flag = PROC_FLAG_SUCCESSFUL_MELEE_SPELL_HIT;

    for (uint32 rank : RANKS)
    {
        CHECK(Dispatches(registry, rank, paladin, &enemy, JUDGEMENT, flag, PROC_EX_NORMAL_HIT));
        CHECK(Dispatches(registry, rank, paladin, &enemy, JUDGEMENT, flag, PROC_EX_CRITICAL_HIT));

        // a miss, the cast end and an event with nothing in it
        CHECK(!Dispatches(registry, rank, paladin, &enemy, JUDGEMENT, flag, PROC_EX_MISS));
        CHECK(!Dispatches(registry, rank, paladin, &enemy, JUDGEMENT, flag, PROC_EX_CAST_END));
        CHECK(!Dispatches(registry, rank, paladin, &enemy, JUDGEMENT, flag, 0));

        // the damage spells of the seals, which start procs of their own, answer none
        for (uint32 spell : { 54158u, 31804u, 20187u })
        {
            CHECK(!Dispatches(registry, rank, paladin, &enemy, spell, flag, PROC_EX_NORMAL_HIT));
        }
    }
}

TEST(PaladinHolyJudgement_TheEnlightenedJudgementsHealsAreStartersOfConvictionsProcsAndNoSeals)
{
    // Both ranks of the heal are triggered casts that start the procs of an aura that can proc from procs (Conviction),
    // and neither is a seal, so Judgement's cast check asks no state of them
    for (uint32 heal : { 87188u, 87189u })
    {
        CHECK(TriggeredCastStartsProcs(heal));
        CHECK(TriggeredCastStartsProcsOf(heal, 0x04080000));
        CHECK(!TriggeredCastStartsProcsOf(heal, 0));
        CHECK_EQ(int(Spells::PaladinSpellSpecific(heal)), int(SPELL_NORMAL));
        CHECK_EQ(int(Spells::HolderAuraState(heal)), int(Spells::NoAuraState));
    }
}
