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

/// Tests of spells/classes/shaman/restoration/Resurgence.cpp: the three rows it registers (an on-proc row on each rank and
/// an effect-value row on the energize), in the game's table too, the share by heal, the mana a value and a word make,
/// the word of 0, and what the proc row answers for a caster with no Water Shield and for a spell or an effect that is not
/// the talent's. Scenario 1722 records the energizes of the six heals in play.

#include "support/TestHarness.h"
#include "spells/classes/shaman/restoration/Resurgence.h"
#include "spells/SpellCooldownMgr.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/EffectValueHook.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/data/SpellMgr.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "game/spells/classes/shaman/ShamanTestHelpers.h"

#include <cstddef>
#include <cstdint>

using namespace ShamanTests;

namespace
{
    uint32 const RESURGENCE_RANK_ONE = 16180;
    uint32 const RESURGENCE_RANK_TWO = 16196;
    uint32 const RESURGENCE_ENERGIZE = 101033;

    /// What the on-proc row of `rank` answers for `owner` at effect `eff` of an event of `procSpell`: 1 for Return(OK), 0
    /// for Return(FAILED), -1 for a body that continues.
    int ProcAnswer(SpellHandlerRegistry& registry, uint32 rank, BareCreature& owner, SpellEffectIndex eff, uint32 procSpell)
    {
        SpellRowStorage auraStorage;
        SpellEntry const& aura = SpellRow(auraStorage, rank);
        SpellRowStorage eventStorage;
        SpellEntry const& event = SpellRow(eventStorage, procSpell);
        HolderStorage holderStorage;
        SpellCooldownMgr cooldowns;
        OnProcContext ctx(owner, NULL, aura, eff, AuraHandle(EmptyHolder(holderStorage)), &event, PROC_FLAG_SUCCESSFUL_POSITIVE_SPELL,
                          PROC_EX_CRITICAL_HIT, 5000, 100, ObjectGuid(), 0, NULL, cooldowns);
        SpellHandlerOutcome<SpellAuraProcResult> const outcome = registry.Dispatch<OnProcHook>(rank, ctx);
        if (!outcome.IsReturn())
        {
            return -1;
        }
        return outcome.GetValue() == SPELL_AURA_PROC_OK ? 1 : 0;
    }
}

TEST(ShamanResurgence_TheFileHoldsItsThreeRowsInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Shaman::RegisterResurgence(registry), uint32(3));
    CHECK_EQ(registry.Count(), std::size_t(3));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(OnProcHook::Key), std::size_t(2));
    CHECK_EQ(registry.CountAt(EffectValueHook::Key), std::size_t(1));
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    for (uint32 rank : { RESURGENCE_RANK_ONE, RESURGENCE_RANK_TWO })
    {
        CHECK(registry.Find<OnProcHook>(rank) != NULL);
        CHECK(game.Find<OnProcHook>(rank) == registry.Find<OnProcHook>(rank));
    }
    // The ranks share one body, and the energize holds the file's value row and no proc row.
    CHECK(registry.Find<OnProcHook>(RESURGENCE_RANK_ONE) == registry.Find<OnProcHook>(RESURGENCE_RANK_TWO));
    CHECK(registry.Find<EffectValueHook>(RESURGENCE_ENERGIZE) != NULL);
    CHECK(game.Find<EffectValueHook>(RESURGENCE_ENERGIZE) == registry.Find<EffectValueHook>(RESURGENCE_ENERGIZE));
    CHECK(registry.Find<OnProcHook>(RESURGENCE_ENERGIZE) == NULL);
}

TEST(ShamanResurgence_TheShareDependsOnTheHealAndIsZeroForAnyOther)
{
    // The full amount for Healing Wave and Greater Healing Wave, three fifths for Healing Surge, Riptide and Unleash
    // Life, a third for Chain Heal (the 4.2.0 text's amounts, in thousandths)
    CHECK_EQ(Shaman::ResurgenceFactor(331), int32(1000));
    CHECK_EQ(Shaman::ResurgenceFactor(77472), int32(1000));
    CHECK_EQ(Shaman::ResurgenceFactor(8004), int32(600));
    CHECK_EQ(Shaman::ResurgenceFactor(61295), int32(600));
    CHECK_EQ(Shaman::ResurgenceFactor(73685), int32(600));
    CHECK_EQ(Shaman::ResurgenceFactor(1064), int32(333));
    // Healing Rain's heal, Earth Shield's heal, a damage spell and no spell at all are not the talent's
    CHECK_EQ(Shaman::ResurgenceFactor(73921), int32(0));
    CHECK_EQ(Shaman::ResurgenceFactor(379), int32(0));
    CHECK_EQ(Shaman::ResurgenceFactor(403), int32(0));
    CHECK_EQ(Shaman::ResurgenceFactor(0), int32(0));
}

TEST(ShamanResurgence_TheManaIsTheScaledValueTimesTheRankAndTheShare)
{
    // The scaled energize at level 85 is 2,292: rank 2 (100) with a share of 1000 returns all of it, with 600 its three
    // fifths, with 333 a third; rank 1 (50) returns half of each
    CHECK_EQ(Shaman::ResurgenceMana(2292, 100 * 1000), int32(2292));
    CHECK_EQ(Shaman::ResurgenceMana(2292, 100 * 600), int32(1375));
    CHECK_EQ(Shaman::ResurgenceMana(2292, 100 * 333), int32(763));
    CHECK_EQ(Shaman::ResurgenceMana(2292, 50 * 1000), int32(1146));
    CHECK_EQ(Shaman::ResurgenceMana(2292, 50 * 600), int32(687));
    CHECK_EQ(Shaman::ResurgenceMana(2292, 50 * 333), int32(381));
    // A word of 0 (an energize cast by something other than the talent) leaves the value; a value of 0 or less is 0
    CHECK_EQ(Shaman::ResurgenceMana(2292, 0), int32(2292));
    CHECK_EQ(Shaman::ResurgenceMana(2292, -5), int32(2292));
    CHECK_EQ(Shaman::ResurgenceMana(0, 60000), int32(0));
    CHECK_EQ(Shaman::ResurgenceMana(-10, 60000), int32(0));
    // No overflow at the largest value
    CHECK_EQ(Shaman::ResurgenceMana(INT32_MAX, 100 * 1000), int32(INT32_MAX));
}

TEST(ShamanResurgence_TheValueRowLeavesACasterWithNoTalentAndAnotherEffectAlone)
{
    SpellHandlerRegistry registry;
    Shaman::RegisterResurgence(registry);
    BareCreature caster;
    caster.Be(50249, 4);
    BareCreature target;
    target.Be(50249, 5);
    SpellRowStorage storage;
    SpellEntry const& energize = SpellRow(storage, RESURGENCE_ENERGIZE);

    // No Resurgence held, so no word: the scaled value stays
    int32 value = 2292;
    EffectValueContext first(caster, &target, energize, EFFECT_INDEX_0, value);
    CHECK(registry.Dispatch<EffectValueHook>(RESURGENCE_ENERGIZE, first).IsContinue());
    CHECK_EQ(value, int32(2292));

    // Another effect of the spell is not the energize
    EffectValueContext second(caster, &target, energize, EFFECT_INDEX_1, value);
    CHECK(registry.Dispatch<EffectValueHook>(RESURGENCE_ENERGIZE, second).IsContinue());
    CHECK_EQ(value, int32(2292));
}

TEST(ShamanResurgence_TheProcRowRefusesACasterWithNoWaterShieldAndASpellThatIsNotTheTalents)
{
    SpellHandlerRegistry registry;
    Shaman::RegisterResurgence(registry);
    BareCreature shaman;
    shaman.Be(50249, 6);

    // No Water Shield (52127 is not held): a failed proc for each of the six heals, whatever the rank
    for (uint32 heal : { 331u, 77472u, 8004u, 61295u, 73685u, 1064u })
    {
        CHECK_EQ(ProcAnswer(registry, RESURGENCE_RANK_TWO, shaman, EFFECT_INDEX_0, heal), 0);
        CHECK_EQ(ProcAnswer(registry, RESURGENCE_RANK_ONE, shaman, EFFECT_INDEX_0, heal), 0);
    }
    // A spell that is none of the six is a failed proc too, and no energize is cast: the caster holds no aura
    CHECK_EQ(ProcAnswer(registry, RESURGENCE_RANK_TWO, shaman, EFFECT_INDEX_0, 73921), 0);
    CHECK(shaman.Auras().GetSpellAuraHolderMap().empty());
    // Another effect of the talent is left to the engine
    CHECK_EQ(ProcAnswer(registry, RESURGENCE_RANK_TWO, shaman, EFFECT_INDEX_1, 331), -1);
}
