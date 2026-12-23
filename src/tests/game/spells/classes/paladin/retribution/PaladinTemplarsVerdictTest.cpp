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

/// Tests of spells/classes/paladin/retribution/TemplarsVerdict.cpp: the three rows it registers (the effect value, the
/// launch and the cast end of Templar's Verdict, 85256), in the game's table and the golden too; the weapon damage
/// percent for 0 to 4 Holy Power spent (30, 90 and 235 for 1, 2 and 3; the effect's own value for the spend a value
/// read outside a cast reports, 0, and for a count the bar cannot hold); and what the row leaves of an effect's value
/// outside a cast. The percent a cast deals at 1, 2 and 3 Holy Power and under Divine Purpose, and the Holy Power an
/// avoided cast leaves, are scenario 2066's; the launch row that spends Divine Purpose and the cast-end row that rolls
/// it are scenario 2083's.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "spells/classes/paladin/retribution/TemplarsVerdict.h"
#include "game/spells/classes/paladin/PaladinTestHelpers.h"
#include "spells/hooks/AfterCastHook.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/EffectValueHook.h"
#include "spells/hooks/LaunchHook.h"
#include "spells/hooks/OnProcHook.h"

#include <cstddef>
#include <utility>

using namespace PaladinTests;

namespace
{
    // Templar's Verdict and the spells around it (Spell.dbc): the spell the row is keyed by, Crusader Strike and Divine
    // Storm, which hold no row of this file.
    uint32 const kTemplarsVerdict = 85256;
    uint32 const kDivineStorm = 53385;

    // The effect-value row's answer for `effect` of Templar's Verdict, given `value`, in a context built outside a
    // cast (which reports no Holy Power spent).
    int32 ValueOutsideACast(SpellHandlerRegistry& registry, SpellEffectIndex effect, int32 value)
    {
        BareCreature paladin;
        paladin.Be(50249, 3);
        SpellRowStorage storage;
        SpellEntry const& spell = SpellRow(storage, kTemplarsVerdict);
        EffectValueContext ctx(paladin, NULL, spell, effect, value);
        CHECK(registry.Dispatch<EffectValueHook>(kTemplarsVerdict, ctx).IsContinue());
        return value;
    }
}

TEST(PaladinTemplarsVerdict_TheFileHoldsItsThreeRowsInTheGameAndTheGolden)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Paladin::RegisterTemplarsVerdict(registry), uint32(3));
    CHECK_EQ(registry.Count(), std::size_t(3));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(EffectValueHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(LaunchHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(AfterCastHook::Key), std::size_t(1));
    CHECK(registry.Find<EffectValueHook>(kTemplarsVerdict) != NULL);
    CHECK(registry.Find<LaunchHook>(kTemplarsVerdict) != NULL);
    CHECK(registry.Find<AfterCastHook>(kTemplarsVerdict) != NULL);
    CHECK(SpellHandlerRegistry::Game().Find<EffectValueHook>(kTemplarsVerdict) ==
          registry.Find<EffectValueHook>(kTemplarsVerdict));
    CHECK(SpellHandlerRegistry::Game().Find<LaunchHook>(kTemplarsVerdict) ==
          registry.Find<LaunchHook>(kTemplarsVerdict));
    CHECK(SpellHandlerRegistry::Game().Find<AfterCastHook>(kTemplarsVerdict) ==
          registry.Find<AfterCastHook>(kTemplarsVerdict));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(EffectValueHook::Key), kTemplarsVerdict)));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(LaunchHook::Key), kTemplarsVerdict)));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AfterCastHook::Key), kTemplarsVerdict)));

    // The spell holds no other hook of this file, and the spells that share its Holy Power hold none of its rows.
    CHECK(registry.Find<CheckProcHook>(kTemplarsVerdict) == NULL);
    CHECK(registry.Find<OnProcHook>(kTemplarsVerdict) == NULL);
    CHECK(registry.Find<EffectValueHook>(CRUSADER_STRIKE) == NULL);
    CHECK(registry.Find<EffectValueHook>(kDivineStorm) == NULL);
}

TEST(PaladinTemplarsVerdict_TheWeaponPercentIs30And90And235ForOneTwoAndThreeHolyPower)
{
    // The 4.3.4 tooltip: 1 Holy Power 30%, 2 Holy Power 90%, 3 Holy Power 235% weapon damage. The effect's own value
    // (30) never changes the answer for a spend the bar holds.
    for (int32 own : { 0, 30, 99 })
    {
        CHECK_EQ(Paladin::TemplarsVerdictPercent(1, own), int32(30));
        CHECK_EQ(Paladin::TemplarsVerdictPercent(2, own), int32(90));
        CHECK_EQ(Paladin::TemplarsVerdictPercent(3, own), int32(235));
    }
}

TEST(PaladinTemplarsVerdict_ASpendOfZeroOrBeyondTheBarGivesTheEffectsOwnValue)
{
    // A value read outside a cast reports 0 spent; the bar holds three at most.
    CHECK_EQ(Paladin::TemplarsVerdictPercent(0, 30), int32(30));
    CHECK_EQ(Paladin::TemplarsVerdictPercent(0, 77), int32(77));
    CHECK_EQ(Paladin::TemplarsVerdictPercent(HOLY_POWER_MAXIMUM + 1, 30), int32(30));
    CHECK_EQ(Paladin::TemplarsVerdictPercent(99, 41), int32(41));
}

TEST(PaladinTemplarsVerdict_TheRowKeepsTheValueOfEveryEffectOutsideACast)
{
    SpellHandlerRegistry registry;
    Paladin::RegisterTemplarsVerdict(registry);

    // No cast, no Holy Power spent: the effect's own value stays, whichever effect is read.
    CHECK_EQ(ValueOutsideACast(registry, EFFECT_INDEX_0, 30), int32(30));
    CHECK_EQ(ValueOutsideACast(registry, EFFECT_INDEX_0, 41), int32(41));
    CHECK_EQ(ValueOutsideACast(registry, EFFECT_INDEX_1, 41), int32(41));
    CHECK_EQ(ValueOutsideACast(registry, EFFECT_INDEX_2, 41), int32(41));
}
