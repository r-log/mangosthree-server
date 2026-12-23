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

/// Tests of spells/classes/paladin/holy/Exorcism.cpp: the five rows it registers, in the game's table and the golden
/// too; the power share Exorcism's first effect adds (0.344 of the greater of attack power and spell power, cut to a
/// whole number); the tick of Glyph of Exorcism's damage over time (20 percent of the hit with its absorbed and
/// resisted parts, over the three ticks); the types the crit is certain against; and what each body does on a bare
/// caster. The hit's damage, the crit and the three ticks in play are scenario 2050's.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "spells/classes/paladin/holy/Exorcism.h"
#include "game/spells/classes/paladin/PaladinTestHelpers.h"
#include "spells/hooks/AfterCastHook.h"
#include "spells/hooks/AfterHitHook.h"
#include "spells/hooks/CritChanceHook.h"
#include "spells/hooks/EffectValueHook.h"
#include "spells/hooks/PreHitHook.h"

#include <cstddef>
#include <utility>

using namespace PaladinTests;

namespace
{
    uint32 const EXORCISM = 879;
    uint32 const GLYPH_OF_EXORCISM = 54934;

    /// A bare creature with a creature type of its own (a bare creature has no template to read it from) and an
    /// attack power field.
    class TypedCreature : public BareCreature
    {
        public:
            uint32 GetCreatureType() const override { return m_type; }

            void BeOfType(uint32 type) { m_type = type; }

            /// His attack power as the field the engine reads holds it; his multiplier stays 0.
            void BeAttackPower(int32 power) { SetInt32Value(UNIT_FIELD_ATTACK_POWER, power); }

        private:
            uint32 m_type = CREATURE_TYPE_HUMANOID;
    };

    /// Puts a holder of `spellId` that holds nothing in `unit`'s holder map, the way an aura he holds stands there.
    void HoldAura(Unit& unit, uint32 spellId, HolderStorage& storage)
    {
        unit.Auras().GetSpellAuraHolderMap().insert(std::make_pair(spellId, &EmptyHolder(storage)));
    }
}

TEST(PaladinExorcism_TheFileHoldsItsFiveRowsInTheGameAndTheGolden)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Paladin::RegisterExorcism(registry), uint32(5));
    CHECK_EQ(registry.Count(), std::size_t(5));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(EffectValueHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(PreHitHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(AfterHitHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(CritChanceHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(AfterCastHook::Key), std::size_t(1));

    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(registry.Find<EffectValueHook>(EXORCISM) != NULL);
    CHECK(registry.Find<PreHitHook>(EXORCISM) != NULL);
    CHECK(registry.Find<AfterHitHook>(EXORCISM) != NULL);
    CHECK(registry.Find<CritChanceHook>(EXORCISM) != NULL);
    CHECK(registry.Find<AfterCastHook>(EXORCISM) != NULL);
    CHECK(game.Find<EffectValueHook>(EXORCISM) == registry.Find<EffectValueHook>(EXORCISM));
    CHECK(game.Find<PreHitHook>(EXORCISM) == registry.Find<PreHitHook>(EXORCISM));
    CHECK(game.Find<AfterHitHook>(EXORCISM) == registry.Find<AfterHitHook>(EXORCISM));
    CHECK(game.Find<CritChanceHook>(EXORCISM) == registry.Find<CritChanceHook>(EXORCISM));
    CHECK(game.Find<AfterCastHook>(EXORCISM) == registry.Find<AfterCastHook>(EXORCISM));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(EffectValueHook::Key), EXORCISM)));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(PreHitHook::Key), EXORCISM)));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AfterHitHook::Key), EXORCISM)));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(CritChanceHook::Key), EXORCISM)));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AfterCastHook::Key), EXORCISM)));

    // The glyph's own spell holds no row.
    CHECK(registry.Find<EffectValueHook>(GLYPH_OF_EXORCISM) == NULL);
    CHECK(registry.Find<PreHitHook>(GLYPH_OF_EXORCISM) == NULL);
}

TEST(PaladinExorcism_TheValueTakesZeroPointThreeFourFourOfTheGreaterOfAttackPowerAndSpellPower)
{
    // Attack power above spell power: 0.344 x 1395 is 479.88, cut to 479.
    CHECK_EQ(Paladin::ExorcismPowerShare(1395.0f, 96), 479);
    // Spell power above attack power: 0.344 x 4321 is 1486.4, cut to 1486.
    CHECK_EQ(Paladin::ExorcismPowerShare(1395.0f, 4321), 1486);
    // Equal powers take the one; 0.344 x 1001 is 344.3.
    CHECK_EQ(Paladin::ExorcismPowerShare(1001.0f, 1001), 344);
    // Not the sum, and not each at 0.15: 10040 attack power and 1500 spell power give 3453 (0.344 x 10040 is 3453.76).
    CHECK_EQ(Paladin::ExorcismPowerShare(10040.0f, 1500), 3453);
    // No power adds nothing, and a spell power below 0 counts as 0.
    CHECK_EQ(Paladin::ExorcismPowerShare(0.0f, 0), 0);
    CHECK_EQ(Paladin::ExorcismPowerShare(0.0f, -500), 0);
    CHECK_EQ(Paladin::ExorcismPowerShare(1395.0f, -500), 479);
}

TEST(PaladinExorcism_TheGlyphsTickIsAFifthOfTheHitOverItsThreeTicks)
{
    // 20 percent of 10000 is 2000, over three ticks 666 each (cut).
    CHECK_EQ(Paladin::ExorcismGlyphTick(10000, 20, 3), 666);
    CHECK_EQ(Paladin::ExorcismGlyphTick(15000, 20, 3), 1000);
    CHECK_EQ(Paladin::ExorcismGlyphTick(1, 20, 3), 0);
    // The percent the glyph holds is the one used.
    CHECK_EQ(Paladin::ExorcismGlyphTick(10000, 30, 3), 1000);
    // A hit of the largest size does not overflow.
    CHECK_EQ(Paladin::ExorcismGlyphTick(4294967295u, 20, 3), 286331153);
    // No ticks, no percent: nothing.
    CHECK_EQ(Paladin::ExorcismGlyphTick(10000, 20, 0), 0);
    CHECK_EQ(Paladin::ExorcismGlyphTick(10000, 20, -1), 0);
    CHECK_EQ(Paladin::ExorcismGlyphTick(10000, 0, 3), 0);
    CHECK_EQ(Paladin::ExorcismGlyphTick(0, 20, 3), 0);
}

TEST(PaladinExorcism_TheCritIsCertainAgainstADemonAndAnUndeadAndNoOtherType)
{
    uint32 const demon = 1u << (CREATURE_TYPE_DEMON - 1);
    uint32 const undead = 1u << (CREATURE_TYPE_UNDEAD - 1);
    CHECK(Paladin::ExorcismAlwaysCrits(demon));
    CHECK(Paladin::ExorcismAlwaysCrits(undead));
    CHECK(Paladin::ExorcismAlwaysCrits(demon | undead));
    for (uint32 type : { uint32(CREATURE_TYPE_BEAST), uint32(CREATURE_TYPE_DRAGONKIN), uint32(CREATURE_TYPE_ELEMENTAL),
                         uint32(CREATURE_TYPE_GIANT), uint32(CREATURE_TYPE_HUMANOID), uint32(CREATURE_TYPE_CRITTER),
                         uint32(CREATURE_TYPE_MECHANICAL) })
    {
        CHECK(!Paladin::ExorcismAlwaysCrits(1u << (type - 1)));
    }
    CHECK(!Paladin::ExorcismAlwaysCrits(0));
}

TEST(PaladinExorcism_TheValueRowAddsTheShareToTheFirstEffectAlone)
{
    SpellHandlerRegistry registry;
    Paladin::RegisterExorcism(registry);
    TypedCreature caster;
    caster.Be(50249, 2);
    caster.BeAttackPower(10040);
    SpellRowStorage storage;
    SpellEntry const& exorcism = SpellRow(storage, EXORCISM);

    // The first effect's value 1000 takes the share of the 10040 attack power (the spell power is 0): 3453.
    int32 value = 1000;
    EffectValueContext first(caster, NULL, exorcism, EFFECT_INDEX_0, value);
    CHECK(registry.Dispatch<EffectValueHook>(EXORCISM, first).IsContinue());
    CHECK_EQ(value, 4453);

    // The second effect, the damage over time, is left as it is.
    value = 1;
    EffectValueContext second(caster, NULL, exorcism, EFFECT_INDEX_1, value);
    CHECK(registry.Dispatch<EffectValueHook>(EXORCISM, second).IsContinue());
    CHECK_EQ(value, 1);
}

TEST(PaladinExorcism_TheDamageOverTimeIsTakenOffTheHitOfACasterWithoutTheGlyph)
{
    SpellHandlerRegistry registry;
    Paladin::RegisterExorcism(registry);
    TypedCreature paladin;
    paladin.Be(50249, 3);
    TypedCreature target;
    target.Be(50249, 2);
    SpellRowStorage storage;
    SpellEntry const& exorcism = SpellRow(storage, EXORCISM);

    // Both effects reach the unit; with no glyph the second is taken off, the first stays.
    uint32 effects = (1u << EFFECT_INDEX_0) | (1u << EFFECT_INDEX_1);
    {
        PreHitContext without(paladin, target, exorcism, NULL, &effects);
        CHECK(registry.Dispatch<PreHitHook>(EXORCISM, without).IsContinue());
    }
    CHECK_EQ(effects, 1u << EFFECT_INDEX_0);

    // With the glyph both stay.
    HolderStorage glyphStorage;
    HoldAura(paladin, GLYPH_OF_EXORCISM, glyphStorage);
    effects = (1u << EFFECT_INDEX_0) | (1u << EFFECT_INDEX_1);
    {
        PreHitContext with(paladin, target, exorcism, NULL, &effects);
        CHECK(registry.Dispatch<PreHitHook>(EXORCISM, with).IsContinue());
    }
    CHECK_EQ(effects, (1u << EFFECT_INDEX_0) | (1u << EFFECT_INDEX_1));
}

TEST(PaladinExorcism_TheCritRowAnswersOneHundredForTheHitAgainstADemonAndAnUndeadAndLeavesOtherTypes)
{
    SpellHandlerRegistry registry;
    Paladin::RegisterExorcism(registry);
    TypedCreature paladin;
    paladin.Be(50249, 3);
    TypedCreature victim;
    victim.Be(50249, 2);
    SpellRowStorage storage;
    SpellEntry const& exorcism = SpellRow(storage, EXORCISM);

    struct Case
    {
        uint32 type;
        float want;
    };
    Case const cases[] =
    {
        { CREATURE_TYPE_UNDEAD, 100.0f },
        { CREATURE_TYPE_DEMON, 100.0f },
        { CREATURE_TYPE_HUMANOID, 12.5f },
        { CREATURE_TYPE_BEAST, 12.5f },
        { CREATURE_TYPE_DRAGONKIN, 12.5f },
        { CREATURE_TYPE_ELEMENTAL, 12.5f },
    };
    for (Case const& one : cases)
    {
        victim.BeOfType(one.type);
        float chance = 12.5f;
        CritChanceContext ctx(paladin, victim, exorcism, SPELL_DIRECT_DAMAGE, chance);
        CHECK(registry.Dispatch<CritChanceHook>(EXORCISM, ctx).IsContinue());
        CHECK_EQ(chance, one.want);
    }

    // A tick of the glyph's damage over time (the periodic kind) keeps the chance it rolls, an Undead's included.
    victim.BeOfType(CREATURE_TYPE_UNDEAD);
    float tickChance = 12.5f;
    CritChanceContext tick(paladin, victim, exorcism, DOT, tickChance);
    CHECK(registry.Dispatch<CritChanceHook>(EXORCISM, tick).IsContinue());
    CHECK_EQ(tickChance, 12.5f);
}

TEST(PaladinExorcism_TheAfterHitRowChangesNothingWithoutTheGlyphOrWithoutItsHolderOnTheTarget)
{
    SpellHandlerRegistry registry;
    Paladin::RegisterExorcism(registry);
    TypedCreature paladin;
    paladin.Be(50249, 3);
    TypedCreature target;
    target.Be(50249, 2);
    SpellRowStorage storage;
    SpellEntry const& exorcism = SpellRow(storage, EXORCISM);

    // No glyph: the row goes on, and the target holds nothing afterwards.
    {
        AfterHitContext noGlyph(paladin, target, exorcism, 5000, false, 100, 50, false);
        CHECK(registry.Dispatch<AfterHitHook>(EXORCISM, noGlyph).IsContinue());
    }
    CHECK(target.Auras().GetSpellAuraHolderMap().empty());

    // The glyph, and no holder of Exorcism on the target (the damage over time was refused): the row goes on.
    HolderStorage glyphStorage;
    HoldAura(paladin, GLYPH_OF_EXORCISM, glyphStorage);
    {
        AfterHitContext noHolder(paladin, target, exorcism, 5000, true, 0, 0, false);
        CHECK(registry.Dispatch<AfterHitHook>(EXORCISM, noHolder).IsContinue());
    }
    CHECK(target.Auras().GetSpellAuraHolderMap().empty());
}
