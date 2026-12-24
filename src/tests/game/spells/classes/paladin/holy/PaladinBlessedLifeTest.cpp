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

/// Tests of spells/classes/paladin/holy/BlessedLife.cpp: the two check rows (ranks 31828 and 31829), in the game's table
/// too, and what the row answers for an event: a hit that dealt damage, a hit an absorb took whole, a white swing, a
/// spell hit, and what it refuses: no damage at all and a tick. The chance and the Holy Power are scenario 2140's.

#include "support/TestHarness.h"
#include "spells/classes/paladin/holy/BlessedLife.h"
#include "spells/data/SpellMgr.h"
#include "game/spells/classes/paladin/PaladinTestHelpers.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/CheckProcHook.h"

#include <cstddef>

using namespace PaladinTests;

namespace
{
    uint32 const BLESSED_LIFE_RANKS[] = { 31828, 31829 };
    uint32 const SPELL_HIT_TAKEN = PROC_FLAG_TAKEN_NEGATIVE_SPELL_HIT;
}

TEST(PaladinBlessedLife_TheFileHoldsItsTwoRowsInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Paladin::RegisterBlessedLife(registry), uint32(2));
    CHECK_EQ(registry.Count(), std::size_t(2));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(CheckProcHook::Key), std::size_t(2));
    for (uint32 rank : BLESSED_LIFE_RANKS)
    {
        CHECK(registry.Find<CheckProcHook>(rank) != NULL);
        CHECK(SpellHandlerRegistry::Game().Find<CheckProcHook>(rank) == registry.Find<CheckProcHook>(rank));
    }
    // 89023 and the server's 32733 have no row of their own.
    CHECK(registry.Find<CheckProcHook>(89023) == NULL);
}

TEST(PaladinBlessedLife_AHitThatDealtDamageOrHadAnAbsorbTakeItWholeStartsTheTalent)
{
    CHECK(Paladin::BlessedLifeTakes(PROC_FLAG_TAKEN_MELEE_HIT, 500, 0));
    CHECK(Paladin::BlessedLifeTakes(SPELL_HIT_TAKEN, 500, 0));
    CHECK(Paladin::BlessedLifeTakes(SPELL_HIT_TAKEN, 0, 500));
    CHECK(Paladin::BlessedLifeTakes(SPELL_HIT_TAKEN, 1, 1));
}

TEST(PaladinBlessedLife_NoDamageAndNoAbsorbStartsNothing)
{
    CHECK(!Paladin::BlessedLifeTakes(PROC_FLAG_TAKEN_MELEE_HIT, 0, 0));
    CHECK(!Paladin::BlessedLifeTakes(SPELL_HIT_TAKEN, 0, 0));
}

TEST(PaladinBlessedLife_ATickOfEitherKindStartsNothing)
{
    CHECK(!Paladin::BlessedLifeTakes(PROC_FLAG_ON_TAKE_PERIODIC, 500, 0));
    CHECK(!Paladin::BlessedLifeTakes(PROC_FLAG_ON_TAKE_PERIODIC | SPELL_HIT_TAKEN, 500, 0));
    CHECK(!Paladin::BlessedLifeTakes(PROC_FLAG_ON_DO_PERIODIC, 0, 500));
}

TEST(PaladinBlessedLife_TheRowAnswersForTheWholeEventOnBothRanks)
{
    SpellHandlerRegistry registry;
    Paladin::RegisterBlessedLife(registry);
    BareCreature paladin;
    paladin.Be(50249, 2);
    BareCreature enemy;
    enemy.Be(50249, 3);
    HolderStorage holderStorage;
    SpellAuraHolder& holder = EmptyHolder(holderStorage);
    SpellRowStorage rankStorage;
    SpellRowStorage hitStorage;
    SpellEntry const& classSpell = SpellRow(hitStorage, 2812);

    for (uint32 rank : BLESSED_LIFE_RANKS)
    {
        SpellEntry const& rankRow = SpellRow(rankStorage, rank);

        // a class spell that hit: accepted, with no spell_proc_event row to apply the class mask after it
        CheckProcContext spellHit(paladin, &enemy, rankRow, AuraHandle(holder), &classSpell, SPELL_HIT_TAKEN,
                                  PROC_EX_NORMAL_HIT, 800);
        SpellHandlerOutcome<bool> outcome = registry.Dispatch<CheckProcHook>(rank, spellHit);
        CHECK(outcome.IsReturn());
        CHECK(outcome.GetValue());

        // a white swing: no spell, damage dealt
        CheckProcContext swing(paladin, &enemy, rankRow, AuraHandle(holder), NULL, PROC_FLAG_TAKEN_MELEE_HIT,
                               PROC_EX_NORMAL_HIT, 800);
        outcome = registry.Dispatch<CheckProcHook>(rank, swing);
        CHECK(outcome.IsReturn());
        CHECK(outcome.GetValue());

        // a hit an absorb took whole
        CheckProcContext absorbed(paladin, &enemy, rankRow, AuraHandle(holder), &classSpell, SPELL_HIT_TAKEN,
                                  PROC_EX_NORMAL_HIT, 0, 800);
        outcome = registry.Dispatch<CheckProcHook>(rank, absorbed);
        CHECK(outcome.IsReturn());
        CHECK(outcome.GetValue());

        // a tick: refused
        CheckProcContext tick(paladin, &enemy, rankRow, AuraHandle(holder), &classSpell, PROC_FLAG_ON_TAKE_PERIODIC,
                              PROC_EX_NORMAL_HIT, 800);
        outcome = registry.Dispatch<CheckProcHook>(rank, tick);
        CHECK(outcome.IsReturn());
        CHECK(!outcome.GetValue());

        // no damage and no absorb: refused
        CheckProcContext none(paladin, &enemy, rankRow, AuraHandle(holder), &classSpell, SPELL_HIT_TAKEN,
                              PROC_EX_NORMAL_HIT, 0);
        outcome = registry.Dispatch<CheckProcHook>(rank, none);
        CHECK(outcome.IsReturn());
        CHECK(!outcome.GetValue());
    }
}
