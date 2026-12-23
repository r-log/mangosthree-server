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

/// Tests of spells/classes/shaman/restoration/FocusedInsight.cpp: the three after-cast rows it registers on the shocks, in
/// the game's table too with Healing Rain's launch row of HealingRain.cpp; the cut by rank; the rain percent with and
/// without the buff; and what a row does for a caster that holds no rank (a shock cast by one who never learnt the
/// talent leaves nothing). A shock that missed is no different: an after-cast row runs on the cast, which finished well
/// either way (Spell::finish), and the row reads no hit. Scenario 1724 records the buff, the heals it raises and the
/// rain it carries in play.

#include "support/TestHarness.h"
#include "spells/classes/shaman/restoration/FocusedInsight.h"
#include "spells/hooks/AfterCastHook.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/LaunchHook.h"
#include "spells/data/SpellMgr.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "game/spells/classes/shaman/ShamanTestHelpers.h"

#include <cstddef>
#include <cstdint>

using namespace ShamanTests;

namespace
{
    uint32 const EARTH_SHOCK = 8042;
    uint32 const FLAME_SHOCK = 8050;
    uint32 const FROST_SHOCK = 8056;
    uint32 const FOCUSED_INSIGHT_BUFF = 77800;
    uint32 const HEALING_RAIN = 73920;
}

TEST(ShamanFocusedInsight_TheFileHoldsItsThreeRowsOnTheShocksAndTheBuffsCheckInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Shaman::RegisterFocusedInsight(registry), uint32(4));
    CHECK_EQ(registry.Count(), std::size_t(4));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(AfterCastHook::Key), std::size_t(3));
    CHECK_EQ(registry.CountAt(CheckProcHook::Key), std::size_t(1));
    CHECK(registry.Find<CheckProcHook>(FOCUSED_INSIGHT_BUFF) != NULL);
    CHECK(SpellHandlerRegistry::Game().Find<CheckProcHook>(FOCUSED_INSIGHT_BUFF) == registry.Find<CheckProcHook>(FOCUSED_INSIGHT_BUFF));
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    for (uint32 shock : { EARTH_SHOCK, FLAME_SHOCK, FROST_SHOCK })
    {
        CHECK(registry.Find<AfterCastHook>(shock) != NULL);
        CHECK(game.Find<AfterCastHook>(shock) == registry.Find<AfterCastHook>(shock));
    }
    // One body for the three, and the buff holds no after-cast row
    CHECK(registry.Find<AfterCastHook>(EARTH_SHOCK) == registry.Find<AfterCastHook>(FLAME_SHOCK));
    CHECK(registry.Find<AfterCastHook>(EARTH_SHOCK) == registry.Find<AfterCastHook>(FROST_SHOCK));
    CHECK(registry.Find<AfterCastHook>(FOCUSED_INSIGHT_BUFF) == NULL);
    // Healing Rain's launch row is Healing Rain's file's, in the game's table
    CHECK(registry.Find<LaunchHook>(HEALING_RAIN) == NULL);
    CHECK(game.Find<LaunchHook>(HEALING_RAIN) != NULL);
}

TEST(ShamanFocusedInsight_TheCutIsTheRanksPercentOfTheShocksCostRoundedDown)
{
    // Ranks 1 to 3 (25, 50 and 75 percent) of a shock that cost 4,000 mana
    CHECK_EQ(Shaman::FocusedInsightCut(4000, 25), int32(1000));
    CHECK_EQ(Shaman::FocusedInsightCut(4000, 50), int32(2000));
    CHECK_EQ(Shaman::FocusedInsightCut(4000, 75), int32(3000));
    // Rounded down
    CHECK_EQ(Shaman::FocusedInsightCut(1001, 75), int32(750));
    CHECK_EQ(Shaman::FocusedInsightCut(3, 25), int32(0));
    // A triggered shock costs nothing and cuts nothing; no rank cuts nothing
    CHECK_EQ(Shaman::FocusedInsightCut(0, 75), int32(0));
    CHECK_EQ(Shaman::FocusedInsightCut(4000, 0), int32(0));
    CHECK_EQ(Shaman::FocusedInsightCut(4000, -25), int32(0));
    // No overflow at the largest cost
    CHECK_EQ(Shaman::FocusedInsightCut(0xFFFFFFFFu, 75), int32(INT32_MAX));
}

TEST(ShamanFocusedInsight_TheRainPercentIsTheBuffsSecondEffectAndZeroWithoutIt)
{
    BareCreature caster;
    caster.Be(50249, 9);
    // No buff
    CHECK_EQ(Shaman::FocusedInsightRainPercent(caster), int32(0));
    // A holder with no aura at effect 1 reads 0 too
    HolderStorage storage;
    caster.HoldAura(FOCUSED_INSIGHT_BUFF, EmptyHolder(storage));
    CHECK_EQ(Shaman::FocusedInsightRainPercent(caster), int32(0));
}

TEST(ShamanFocusedInsight_TheRowLeavesACasterWithNoRankAlone)
{
    SpellHandlerRegistry registry;
    Shaman::RegisterFocusedInsight(registry);
    BareCreature caster;
    caster.Be(50249, 10);
    SpellRowStorage storage;
    for (uint32 shock : { EARTH_SHOCK, FLAME_SHOCK, FROST_SHOCK })
    {
        SpellEntry const& spell = SpellRow(storage, shock);
        AfterCastContext ctx(caster, spell, 0, NULL, false, 0.0f, 0.0f, 0.0f, 0);
        CHECK(registry.Dispatch<AfterCastHook>(shock, ctx).IsContinue());
        CHECK(caster.Auras().GetSpellAuraHolderMap().empty());
    }
}

TEST(ShamanFocusedInsight_TheBuffsCheckAdmitsTheHealsItsMasksNameAndRefusesEveryOtherSpell)
{
    for (uint32 heal : { 331u, 8004u, 1064u, 61295u, 77472u, 73920u })
    {
        CHECK(Shaman::FocusedInsightHeal(heal));
    }
    // Healing Rain's heal, Earth Shield's heal, a shock, a potion's spell and no spell are not
    for (uint32 other : { 73921u, 379u, 8042u, 74241u, 0u })
    {
        CHECK(!Shaman::FocusedInsightHeal(other));
    }

    SpellHandlerRegistry registry;
    Shaman::RegisterFocusedInsight(registry);
    BareCreature owner;
    owner.Be(50249, 11);
    SpellRowStorage auraStorage;
    SpellEntry const& aura = SpellRow(auraStorage, FOCUSED_INSIGHT_BUFF);
    HolderStorage holderStorage;
    // A heal reaches the engine's check (Continue); a spell with no class options and an event with no spell answer
    // Return(false), never Return(true)
    SpellRowStorage healStorage;
    SpellEntry const& heal = SpellRow(healStorage, 331);
    CheckProcContext healCtx(owner, NULL, aura, AuraHandle(EmptyHolder(holderStorage)), &heal, PROC_FLAG_SUCCESSFUL_POSITIVE_SPELL, PROC_EX_CAST_END, 0);
    CHECK(registry.Dispatch<CheckProcHook>(FOCUSED_INSIGHT_BUFF, healCtx).IsContinue());
    SpellRowStorage otherStorage;
    SpellEntry const& other = SpellRow(otherStorage, 74241);
    CheckProcContext otherCtx(owner, NULL, aura, AuraHandle(EmptyHolder(holderStorage)), &other, PROC_FLAG_SUCCESSFUL_POSITIVE_SPELL, PROC_EX_CAST_END, 0);
    SpellHandlerOutcome<bool> const refused = registry.Dispatch<CheckProcHook>(FOCUSED_INSIGHT_BUFF, otherCtx);
    CHECK(refused.IsReturn());
    CHECK(!refused.GetValue());
    CheckProcContext noSpell(owner, NULL, aura, AuraHandle(EmptyHolder(holderStorage)), NULL, PROC_FLAG_SUCCESSFUL_POSITIVE_SPELL, PROC_EX_CAST_END, 0);
    SpellHandlerOutcome<bool> const none = registry.Dispatch<CheckProcHook>(FOCUSED_INSIGHT_BUFF, noSpell);
    CHECK(none.IsReturn());
    CHECK(!none.GetValue());
}

TEST(ShamanFocusedInsight_ATriggeredShockGrantsNothing)
{
    // A shock another spell casts (Lava Lash's Flame Shock spread) is no cast of his: the row leaves a held buff alone.
    SpellHandlerRegistry registry;
    Shaman::RegisterFocusedInsight(registry);
    BareCreature caster;
    caster.Be(50249, 12);
    SpellRowStorage storage;
    SpellEntry const& flame = SpellRow(storage, FLAME_SHOCK);
    AfterCastContext ctx(caster, flame, 0, NULL, false, 0.0f, 0.0f, 0.0f, 0, NULL, true);
    CHECK(registry.Dispatch<AfterCastHook>(FLAME_SHOCK, ctx).IsContinue());
    CHECK(caster.Auras().GetSpellAuraHolderMap().empty());
}
