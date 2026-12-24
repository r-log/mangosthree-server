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

/// Tests of spells/classes/paladin/protection/SacredDuty.cpp: the three check-proc rows it registers (the two ranks,
/// one body, and the buff 85433), in the game's table and the golden too; what the talent's check answers for a
/// landed Judgement, for Avenger's Shield and for every other event; and what the buff's check answers for a Shield of
/// the Righteous that landed, one that missed, was dodged or parried, and the cast end. The rolls and the critical
/// strike are scenarios 2179 and 2180's: a cast needs a map.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "spells/classes/paladin/protection/SacredDuty.h"
#include "spells/data/SpellMgr.h"
#include "game/spells/classes/paladin/PaladinTestHelpers.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/CheckProcHook.h"

#include <cstddef>
#include <utility>

using namespace PaladinTests;

namespace
{
    // The two ranks of Sacred Duty, the buff they give, Avenger's Shield and Shield of the Righteous (Spell.dbc).
    uint32 const RANKS[] = { 53709, 53710 };
    uint32 const kBuff = 85433;
    uint32 const kAvengersShield = 31935;
    uint32 const kShieldOfTheRighteous = 53600;

    // The check row's answer for the aura `aura` to an event of `procSpell` with `procEx`: true when it keeps the
    // holder.
    bool Keeps(SpellHandlerRegistry& registry, uint32 aura, Unit const& owner, Unit const* victim, uint32 procSpell,
               uint32 procEx)
    {
        SpellRowStorage auraStorage;
        SpellRowStorage spellStorage;
        HolderStorage holderStorage;
        SpellEntry const& auraRow = SpellRow(auraStorage, aura);
        SpellEntry const& proc = SpellRow(spellStorage, procSpell);
        CheckProcContext ctx(owner, victim, auraRow, AuraHandle(EmptyHolder(holderStorage)), &proc,
                             PROC_FLAG_SUCCESSFUL_MELEE_SPELL_HIT, procEx, 0);
        SpellHandlerOutcome<bool> const outcome = registry.Dispatch<CheckProcHook>(aura, ctx);
        return outcome.IsReturn() && outcome.GetValue();
    }
}

TEST(PaladinSacredDuty_TheFileHoldsItsThreeRowsInTheGameAndTheGolden)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Paladin::RegisterSacredDuty(registry), uint32(3));
    CHECK_EQ(registry.Count(), std::size_t(3));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(CheckProcHook::Key), std::size_t(3));

    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    for (uint32 aura : { RANKS[0], RANKS[1], kBuff })
    {
        CHECK(registry.Find<CheckProcHook>(aura) != NULL);
        CHECK(game.Find<CheckProcHook>(aura) == registry.Find<CheckProcHook>(aura));
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(CheckProcHook::Key), aura)));
    }
    CHECK(registry.Find<CheckProcHook>(RANKS[1]) == registry.Find<CheckProcHook>(RANKS[0]));
    CHECK(registry.Find<CheckProcHook>(kBuff) != registry.Find<CheckProcHook>(RANKS[0]));
}

TEST(PaladinSacredDuty_TheTalentRollsForALandedJudgementAndEachHitOfAvengersShield)
{
    CHECK(Paladin::SacredDutyRolls(JUDGEMENT, PROC_EX_NORMAL_HIT));
    CHECK(Paladin::SacredDutyRolls(JUDGEMENT, PROC_EX_CRITICAL_HIT));
    CHECK(Paladin::SacredDutyRolls(kAvengersShield, PROC_EX_NORMAL_HIT));
    CHECK(Paladin::SacredDutyRolls(kAvengersShield, PROC_EX_CRITICAL_HIT));

    // the cast end, a miss, a dodge and nothing, for either spell
    for (uint32 spell : { JUDGEMENT, kAvengersShield })
    {
        CHECK(!Paladin::SacredDutyRolls(spell, PROC_EX_CAST_END));
        CHECK(!Paladin::SacredDutyRolls(spell, PROC_EX_MISS));
        CHECK(!Paladin::SacredDutyRolls(spell, PROC_EX_DODGE));
        CHECK(!Paladin::SacredDutyRolls(spell, 0));
    }

    // the judgements of the seals, Crusader Strike, Shield of the Righteous, a swing (no spell) and an id none holds
    for (uint32 spell : { 20187u, 31804u, 54158u, 35395u, kShieldOfTheRighteous, 0u, 1u })
    {
        CHECK(!Paladin::SacredDutyRolls(spell, PROC_EX_NORMAL_HIT));
        CHECK(!Paladin::SacredDutyRolls(spell, PROC_EX_CRITICAL_HIT));
    }
}

TEST(PaladinSacredDuty_TheBuffsChargeGoesWithAShieldOfTheRighteousThatLandedAndNothingElse)
{
    CHECK(Paladin::SacredDutyChargeGoes(kShieldOfTheRighteous, PROC_EX_NORMAL_HIT));
    CHECK(Paladin::SacredDutyChargeGoes(kShieldOfTheRighteous, PROC_EX_CRITICAL_HIT));
    CHECK(Paladin::SacredDutyChargeGoes(kShieldOfTheRighteous, PROC_EX_NORMAL_HIT | PROC_EX_BLOCK));

    // the cast end, a miss, a dodge, a parry and nothing
    CHECK(!Paladin::SacredDutyChargeGoes(kShieldOfTheRighteous, PROC_EX_CAST_END));
    CHECK(!Paladin::SacredDutyChargeGoes(kShieldOfTheRighteous, PROC_EX_MISS));
    CHECK(!Paladin::SacredDutyChargeGoes(kShieldOfTheRighteous, PROC_EX_DODGE));
    CHECK(!Paladin::SacredDutyChargeGoes(kShieldOfTheRighteous, PROC_EX_PARRY));
    CHECK(!Paladin::SacredDutyChargeGoes(kShieldOfTheRighteous, 0));

    // any other spell with a landed hit: Crusader Strike, Judgement, Avenger's Shield, a swing and an id none holds
    for (uint32 spell : { 35395u, JUDGEMENT, kAvengersShield, 0u, 1u })
    {
        CHECK(!Paladin::SacredDutyChargeGoes(spell, PROC_EX_NORMAL_HIT));
        CHECK(!Paladin::SacredDutyChargeGoes(spell, PROC_EX_CRITICAL_HIT));
    }
}

TEST(PaladinSacredDuty_EachRowAnswersItsOwnTableThroughTheRegistry)
{
    SpellHandlerRegistry registry;
    Paladin::RegisterSacredDuty(registry);
    BareCreature paladin;
    paladin.Be(50249, 2);
    BareCreature camel;
    camel.Be(50249, 3);

    for (uint32 rank : RANKS)
    {
        CHECK(Keeps(registry, rank, paladin, &camel, JUDGEMENT, PROC_EX_NORMAL_HIT));
        CHECK(Keeps(registry, rank, paladin, &camel, kAvengersShield, PROC_EX_CRITICAL_HIT));
        CHECK(!Keeps(registry, rank, paladin, &camel, JUDGEMENT, PROC_EX_CAST_END));
        CHECK(!Keeps(registry, rank, paladin, &camel, kAvengersShield, PROC_EX_MISS));
        CHECK(!Keeps(registry, rank, paladin, &camel, CRUSADER_STRIKE, PROC_EX_NORMAL_HIT));
        CHECK(!Keeps(registry, rank, paladin, &camel, kShieldOfTheRighteous, PROC_EX_NORMAL_HIT));
    }

    CHECK(Keeps(registry, kBuff, paladin, &camel, kShieldOfTheRighteous, PROC_EX_NORMAL_HIT));
    CHECK(Keeps(registry, kBuff, paladin, &camel, kShieldOfTheRighteous, PROC_EX_CRITICAL_HIT));
    CHECK(!Keeps(registry, kBuff, paladin, &camel, kShieldOfTheRighteous, PROC_EX_CAST_END));
    CHECK(!Keeps(registry, kBuff, paladin, &camel, kShieldOfTheRighteous, PROC_EX_MISS));
    CHECK(!Keeps(registry, kBuff, paladin, &camel, kShieldOfTheRighteous, PROC_EX_DODGE));
    CHECK(!Keeps(registry, kBuff, paladin, &camel, CRUSADER_STRIKE, PROC_EX_NORMAL_HIT));
    CHECK(!Keeps(registry, kBuff, paladin, &camel, JUDGEMENT, PROC_EX_NORMAL_HIT));
}
