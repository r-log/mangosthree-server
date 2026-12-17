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

/// Tests of spells/classes/paladin/holy/SealOfInsight.cpp: the one row it registers, in the game's table too, the mana
/// 4 percent of the base mana of a level 85 paladin (23422) is, and what the row does for the proc's two effects: the
/// energize takes its percent of the caster's base mana (a caster of 23422 gets 937 of the 4 the effect holds), the heal
/// is left as it is. The proc in play is scenario 2019's.

#include "TestHarness.h"
#include "spells/classes/paladin/holy/SealOfInsight.h"
#include "spells/data/SpellMgr.h"
#include "spells/paladin/PaladinTestHelpers.h"

#include <cstddef>

using namespace PaladinTests;

namespace
{
    /// The value the effect-value row leaves at effect `eff` of the proc for a caster of `baseMana`, from `value`.
    int32 ValueAt(SpellHandlerRegistry& registry, uint32 baseMana, SpellEffectIndex eff, int32 value)
    {
        BareCreature caster;
        caster.Be(50249, 2);
        caster.BeBaseMana(baseMana);
        SpellRowStorage storage;
        SpellEntry const& proc = SpellRow(storage, SEAL_OF_INSIGHT_PROC);
        EffectValueContext ctx(caster, NULL, proc, eff, value);
        CHECK(registry.Dispatch<EffectValueHook>(SEAL_OF_INSIGHT_PROC, ctx).IsContinue());
        return value;
    }
}

TEST(PaladinSealOfInsight_TheFileHoldsItsOneRowInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Paladin::RegisterSealOfInsight(registry), uint32(1));
    CHECK_EQ(registry.Count(), std::size_t(1));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(EffectValueHook::Key), std::size_t(1));
    CHECK(registry.Find<EffectValueHook>(SEAL_OF_INSIGHT_PROC) != NULL);
    CHECK(SpellHandlerRegistry::Game().Find<EffectValueHook>(SEAL_OF_INSIGHT_PROC) ==
          registry.Find<EffectValueHook>(SEAL_OF_INSIGHT_PROC));
    // The seal's own aura holds no row: its proc is the engine's.
    CHECK(registry.Find<EffectValueHook>(SEAL_OF_INSIGHT) == NULL);
    CHECK(registry.Find<OnProcHook>(SEAL_OF_INSIGHT) == NULL);
}

TEST(PaladinSealOfInsight_TheProcRestoresTheRoundedPercentOfBaseMana)
{
    // 4 percent of 23422 (a level 85 paladin's base mana) is 936.88: 937 to the nearest point.
    CHECK_EQ(Paladin::SealOfInsightMana(23422, 4), int32(937));
    // A part below half rounds down and half or more up: 4 percent of 12512 is 500.48 and of 12513 500.52; 5 percent of
    // 9 is 0.45 and of 10 exactly 0.5.
    CHECK_EQ(Paladin::SealOfInsightMana(12512, 4), int32(500));
    CHECK_EQ(Paladin::SealOfInsightMana(12513, 4), int32(501));
    CHECK_EQ(Paladin::SealOfInsightMana(9, 5), int32(0));
    CHECK_EQ(Paladin::SealOfInsightMana(10, 5), int32(1));
    // No base mana gives none, and the percent is the effect's: 100 gives the whole base.
    CHECK_EQ(Paladin::SealOfInsightMana(0, 4), int32(0));
    CHECK_EQ(Paladin::SealOfInsightMana(23422, 100), int32(23422));
    CHECK_EQ(Paladin::SealOfInsightMana(23422, 0), int32(0));
}

TEST(PaladinSealOfInsight_TheRowTurnsTheEnergizesPercentIntoManaAndLeavesTheHealAlone)
{
    SpellHandlerRegistry registry;
    Paladin::RegisterSealOfInsight(registry);

    // The energize (effect 1) holds 4: a caster of 23422 base mana gets 937, one of 10000 gets 400.
    CHECK_EQ(ValueAt(registry, 23422, EFFECT_INDEX_1, 4), int32(937));
    CHECK_EQ(ValueAt(registry, 10000, EFFECT_INDEX_1, 4), int32(400));
    // The heal (effect 0) and the third effect keep their values.
    CHECK_EQ(ValueAt(registry, 23422, EFFECT_INDEX_0, 4), int32(4));
    CHECK_EQ(ValueAt(registry, 23422, EFFECT_INDEX_2, 4), int32(4));
}
