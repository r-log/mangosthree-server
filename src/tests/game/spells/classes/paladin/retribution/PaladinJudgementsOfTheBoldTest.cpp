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

/// Tests of spells/classes/paladin/retribution/JudgementsOfTheBold.cpp: the one row it registers (the aura amount of
/// 89906), in the game's table and the golden too; the mana of one tick (a quarter of the base mana over ten ticks,
/// 586 at the 23422 a level 85 paladin has) and the ticks of an aura; what the row leaves of an amount it does not
/// own; and the cast-end body, which casts nothing for a paladin who holds no talent. The holder, its ten ticks and the
/// refresh that keeps the tick phase are scenario 2068's: a cast needs a map.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "spells/classes/paladin/retribution/JudgementsOfTheBold.h"
#include "game/spells/classes/paladin/PaladinTestHelpers.h"
#include "spells/hooks/AfterCastHook.h"
#include "spells/hooks/AuraAmountHook.h"
#include "spells/hooks/PeriodicTickHook.h"

#include <cstddef>
#include <utility>

using namespace PaladinTests;

namespace
{
    // Judgements of the Bold's passive and the mana it gives (Spell.dbc), and the base mana of a level 85 paladin.
    uint32 const kJudgementsOfTheBold = 89901;
    uint32 const kBoldMana = 89906;
    uint32 const kBaseManaAt85 = 23422;

    // The amount row's answer for `effect` of 89906 with the caster `paladin` (NULL for none), given `amount`: the
    // spell's row holds no data in the test's store, so no tick count is known.
    int32 AmountOf(SpellHandlerRegistry& registry, BareCreature* paladin, BareCreature& target, SpellEffectIndex effect,
                   int32 amount)
    {
        SpellRowStorage storage;
        AuraAmountContext ctx(paladin, target, SpellRow(storage, kBoldMana), effect, amount);
        CHECK(registry.Dispatch<AuraAmountHook>(kBoldMana, ctx).IsContinue());
        return amount;
    }
}

TEST(PaladinJudgementsOfTheBold_TheFileHoldsItsTwoRowsInTheGameAndTheGolden)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Paladin::RegisterJudgementsOfTheBold(registry), uint32(2));
    CHECK_EQ(registry.Count(), std::size_t(2));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(AuraAmountHook::Key), std::size_t(1));
    CHECK(registry.Find<AuraAmountHook>(kBoldMana) != NULL);
    CHECK(SpellHandlerRegistry::Game().Find<AuraAmountHook>(kBoldMana) == registry.Find<AuraAmountHook>(kBoldMana));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AuraAmountHook::Key), kBoldMana)));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(PeriodicTickHook::Key), kBoldMana)));

    // The talent's passive holds no row of this file: the cast-end row on Judgement is Judgement.cpp's.
    CHECK(registry.Find<AuraAmountHook>(kJudgementsOfTheBold) == NULL);
    CHECK(registry.Find<AfterCastHook>(JUDGEMENT) == NULL);
    CHECK(registry.Find<AfterCastHook>(kBoldMana) == NULL);
}

TEST(PaladinJudgementsOfTheBold_ATickIsAQuarterOfTheBaseManaOverTenTicksRoundedToTheNearestMana)
{
    // 25 percent of 23422 over 10 ticks is 585.55: 586. Ten of them give 5860, within a mana of the quarter (5855.5).
    CHECK_EQ(Paladin::BoldTickMana(kBaseManaAt85, 25, 10), int32(586));
    CHECK_EQ(Paladin::BoldTickMana(1000, 25, 10), int32(25));
    // the percent and the ticks are the data's: another percent, another tick count
    CHECK_EQ(Paladin::BoldTickMana(kBaseManaAt85, 50, 10), int32(1171));
    CHECK_EQ(Paladin::BoldTickMana(kBaseManaAt85, 25, 5), int32(1171));
    // a half mana rounds up, a smaller part down
    CHECK_EQ(Paladin::BoldTickMana(20, 25, 10), int32(1));
    CHECK_EQ(Paladin::BoldTickMana(19, 25, 10), int32(0));
    // no mana, no percent or a negative one, and no ticks give none
    CHECK_EQ(Paladin::BoldTickMana(0, 25, 10), int32(0));
    CHECK_EQ(Paladin::BoldTickMana(kBaseManaAt85, 0, 10), int32(0));
    CHECK_EQ(Paladin::BoldTickMana(kBaseManaAt85, -25, 10), int32(0));
    CHECK_EQ(Paladin::BoldTickMana(kBaseManaAt85, 25, 0), int32(0));
    // a base mana that fills the whole 32 bits does not overflow
    CHECK_EQ(Paladin::BoldTickMana(4000000000u, 25, 10), int32(100000000));
}

TEST(PaladinJudgementsOfTheBold_TheTicksCarryTheFractionBetweenThem)
{
    // 585.55 a tick: 585 and 586 by turns, and the ten together the quarter of the base mana
    uint32 total = 0;
    for (uint32 tick = 1; tick <= 10; ++tick)
    {
        total += Paladin::BoldTickManaAt(kBaseManaAt85, 25, 10, tick);
    }
    CHECK_EQ(Paladin::BoldTickManaAt(kBaseManaAt85, 25, 10, 1), uint32(585));
    CHECK_EQ(Paladin::BoldTickManaAt(kBaseManaAt85, 25, 10, 2), uint32(586));
    CHECK_EQ(total, uint32(5855));
    CHECK_EQ(Paladin::BoldTickManaAt(kBaseManaAt85, 25, 0, 1), uint32(0));
    CHECK_EQ(Paladin::BoldTickManaAt(kBaseManaAt85, 25, 10, 0), uint32(0));
}

TEST(PaladinJudgementsOfTheBold_TheTicksOfAnAuraAreTheWholePeriodsInItsDuration)
{
    // 89906: 10 s at a tick of 1000 ms.
    CHECK_EQ(Paladin::BoldTicks(10000, 1000), uint32(10));
    CHECK_EQ(Paladin::BoldTicks(10500, 1000), uint32(10));
    CHECK_EQ(Paladin::BoldTicks(9999, 1000), uint32(9));
    CHECK_EQ(Paladin::BoldTicks(10000, 2000), uint32(5));
    // an aura that has no duration or no period makes none
    CHECK_EQ(Paladin::BoldTicks(0, 1000), uint32(0));
    CHECK_EQ(Paladin::BoldTicks(-1, 1000), uint32(0));
    CHECK_EQ(Paladin::BoldTicks(10000, 0), uint32(0));
}

TEST(PaladinJudgementsOfTheBold_TheRowKeepsTheAmountOfAnotherEffectAndOfACasterThatIsNotFound)
{
    SpellHandlerRegistry registry;
    Paladin::RegisterJudgementsOfTheBold(registry);
    BareCreature paladin;
    paladin.Be(50249, 2);
    paladin.BeBaseMana(kBaseManaAt85);
    BareCreature target;
    target.Be(50249, 3);

    // only the first effect is the tick; with no caster nothing is reckoned
    CHECK_EQ(AmountOf(registry, &paladin, target, EFFECT_INDEX_1, 25), int32(25));
    CHECK_EQ(AmountOf(registry, &paladin, target, EFFECT_INDEX_2, 25), int32(25));
    CHECK_EQ(AmountOf(registry, NULL, target, EFFECT_INDEX_0, 25), int32(25));
    // the first effect of a spell with no data (the test's store holds none) has no ticks, so the percent stays
    CHECK_EQ(AmountOf(registry, &paladin, target, EFFECT_INDEX_0, 25), int32(25));
}

TEST(PaladinJudgementsOfTheBold_ThePaladinWithNoTalentCastsNothing)
{
    BareCreature paladin;
    paladin.Be(50249, 2);
    paladin.BeBaseMana(kBaseManaAt85);
    BareCreature camel;
    camel.Be(50249, 3);
    SpellRowStorage storage;

    // a cast-end context of Judgement at an enemy: the body casts no 89906 and leaves no aura on either unit
    AfterCastContext ctx(paladin, SpellRow(storage, JUDGEMENT), 1, &camel, false, 0.0f, 0.0f, 0.0f, 0);
    Paladin::JudgementsOfTheBoldAfter(ctx);
    CHECK(paladin.Auras().GetSpellAuraHolderMap().empty());
    CHECK(camel.Auras().GetSpellAuraHolderMap().empty());
}
