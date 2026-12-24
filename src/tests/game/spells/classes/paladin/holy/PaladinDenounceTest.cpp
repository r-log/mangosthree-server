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

/// Tests of spells/classes/paladin/holy/Denounce.cpp: the two check rows (ranks 31825 and 85510), in the game's table
/// too, what the row accepts (a normal or critical hit of Exorcism) and what it refuses (another spell, a swing, a miss,
/// a tick of the glyph's damage over time), and the pair Exorcism and 85509 in the stacking table. The chance and the
/// crit chance of the target are scenarios 2141's and 2142's.

#include "support/TestHarness.h"
#include "spells/classes/paladin/holy/Denounce.h"
#include "spells/data/SpellMgr.h"
#include "spells/data/tables/StackingTables.h"
#include "game/spells/classes/paladin/PaladinTestHelpers.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/CheckProcHook.h"

#include <cstddef>

using namespace PaladinTests;

namespace
{
    uint32 const DENOUNCE_RANKS[] = { 31825, 85510 };
    uint32 const EXORCISM_SPELL = 879;
    uint32 const DENOUNCE_AURA = 85509;
}

TEST(PaladinDenounce_TheFileHoldsItsTwoRowsInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Paladin::RegisterDenounce(registry), uint32(2));
    CHECK_EQ(registry.Count(), std::size_t(2));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(CheckProcHook::Key), std::size_t(2));
    for (uint32 rank : DENOUNCE_RANKS)
    {
        CHECK(registry.Find<CheckProcHook>(rank) != NULL);
        CHECK(SpellHandlerRegistry::Game().Find<CheckProcHook>(rank) == registry.Find<CheckProcHook>(rank));
    }
    CHECK(registry.Find<CheckProcHook>(DENOUNCE_AURA) == NULL);
}

TEST(PaladinDenounce_OnlyAHitOfExorcismStartsTheTalent)
{
    CHECK(Paladin::DenounceTakes(EXORCISM_SPELL, PROC_FLAG_SUCCESSFUL_NEGATIVE_SPELL_HIT, PROC_EX_NORMAL_HIT));
    CHECK(Paladin::DenounceTakes(EXORCISM_SPELL, PROC_FLAG_SUCCESSFUL_NEGATIVE_SPELL_HIT, PROC_EX_CRITICAL_HIT));

    // another spell, a swing (no spell), a miss and an event with no hit kind
    CHECK(!Paladin::DenounceTakes(2812, PROC_FLAG_SUCCESSFUL_NEGATIVE_SPELL_HIT, PROC_EX_NORMAL_HIT));
    CHECK(!Paladin::DenounceTakes(0, PROC_FLAG_SUCCESSFUL_MELEE_HIT, PROC_EX_NORMAL_HIT));
    CHECK(!Paladin::DenounceTakes(EXORCISM_SPELL, PROC_FLAG_SUCCESSFUL_NEGATIVE_SPELL_HIT, PROC_EX_NONE));
    CHECK(!Paladin::DenounceTakes(EXORCISM_SPELL, PROC_FLAG_SUCCESSFUL_NEGATIVE_SPELL_HIT, PROC_EX_CAST_END));
}

TEST(PaladinDenounce_ATickOfTheGlyphsDamageOverTimeStartsNothing)
{
    CHECK(!Paladin::DenounceTakes(EXORCISM_SPELL, PROC_FLAG_ON_DO_PERIODIC, PROC_EX_NORMAL_HIT));
    CHECK(!Paladin::DenounceTakes(EXORCISM_SPELL, PROC_FLAG_ON_DO_PERIODIC | PROC_FLAG_SUCCESSFUL_NEGATIVE_SPELL_HIT,
                                  PROC_EX_CRITICAL_HIT));
    CHECK(!Paladin::DenounceTakes(EXORCISM_SPELL, PROC_FLAG_ON_TAKE_PERIODIC, PROC_EX_NORMAL_HIT));
}

TEST(PaladinDenounce_TheRowAnswersForTheWholeEventOnBothRanks)
{
    SpellHandlerRegistry registry;
    Paladin::RegisterDenounce(registry);
    BareCreature paladin;
    paladin.Be(50249, 2);
    BareCreature enemy;
    enemy.Be(50249, 3);
    HolderStorage holderStorage;
    SpellAuraHolder& holder = EmptyHolder(holderStorage);
    SpellRowStorage rankStorage;
    SpellRowStorage exorcismStorage;
    SpellRowStorage wrathStorage;
    SpellEntry const& exorcism = SpellRow(exorcismStorage, EXORCISM_SPELL);
    SpellEntry const& wrath = SpellRow(wrathStorage, HOLY_WRATH);

    for (uint32 rank : DENOUNCE_RANKS)
    {
        SpellEntry const& rankRow = SpellRow(rankStorage, rank);

        CheckProcContext hit(paladin, &enemy, rankRow, AuraHandle(holder), &exorcism,
                             PROC_FLAG_SUCCESSFUL_NEGATIVE_SPELL_HIT, PROC_EX_NORMAL_HIT, 900);
        SpellHandlerOutcome<bool> outcome = registry.Dispatch<CheckProcHook>(rank, hit);
        CHECK(outcome.IsReturn());
        CHECK(outcome.GetValue());

        CheckProcContext other(paladin, &enemy, rankRow, AuraHandle(holder), &wrath,
                               PROC_FLAG_SUCCESSFUL_NEGATIVE_SPELL_HIT, PROC_EX_NORMAL_HIT, 900);
        outcome = registry.Dispatch<CheckProcHook>(rank, other);
        CHECK(outcome.IsReturn());
        CHECK(!outcome.GetValue());

        CheckProcContext swing(paladin, &enemy, rankRow, AuraHandle(holder), NULL, PROC_FLAG_SUCCESSFUL_MELEE_HIT,
                               PROC_EX_NORMAL_HIT, 900);
        outcome = registry.Dispatch<CheckProcHook>(rank, swing);
        CHECK(outcome.IsReturn());
        CHECK(!outcome.GetValue());

        CheckProcContext tick(paladin, &enemy, rankRow, AuraHandle(holder), &exorcism, PROC_FLAG_ON_DO_PERIODIC,
                              PROC_EX_NORMAL_HIT, 100);
        outcome = registry.Dispatch<CheckProcHook>(rank, tick);
        CHECK(outcome.IsReturn());
        CHECK(!outcome.GetValue());
    }
}

TEST(PaladinDenounce_ExorcismsHolderAndDenounceStandTogetherInEitherOrder)
{
    CHECK(Spells::PaladinSpellsStack(EXORCISM_SPELL, DENOUNCE_AURA));
    CHECK(Spells::PaladinSpellsStack(DENOUNCE_AURA, EXORCISM_SPELL));

    // the pair is these two ids alone: neither with itself, nor with the other paladin buffs of the table
    CHECK(!Spells::PaladinSpellsStack(DENOUNCE_AURA, DENOUNCE_AURA));
    CHECK(!Spells::PaladinSpellsStack(EXORCISM_SPELL, EXORCISM_SPELL));
    CHECK(!Spells::PaladinSpellsStack(DENOUNCE_AURA, 31884));
    CHECK(!Spells::PaladinSpellsStack(31884, DENOUNCE_AURA));
    CHECK(!Spells::PaladinSpellsStack(EXORCISM_SPELL, 31884));
}
