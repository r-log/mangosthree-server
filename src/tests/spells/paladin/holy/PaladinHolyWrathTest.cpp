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

/// Tests of spells/classes/paladin/holy/HolyWrath.cpp: the four rows it registers, in the game's table and the golden
/// too; the share each of one to five targets takes (the base and 0.61 of the Holy spell power, divided); the types the
/// stun takes with and without Glyph of Holy Wrath; the types the divisor counts (every one but a critter); and what
/// each body does on a bare caster (the value of a cast outside any cast, the stun taken off the units that are not of
/// the types, the target row's count of the caster alone and of a list of critters). The damage each target takes, the
/// stun on each and the critter's place in the divisor in play are scenario 2051's.

#include "TestHarness.h"
#include "SpellHandlerGolden.h"
#include "spells/classes/paladin/holy/HolyWrath.h"
#include "spells/paladin/PaladinTestHelpers.h"

#include <cstddef>
#include <list>
#include <utility>

using namespace PaladinTests;

namespace
{
    uint32 const GLYPH_OF_HOLY_WRATH = 56420;

    /// A bare creature with a creature type of its own (a bare creature has no template to read it from).
    class TypedCreature : public BareCreature
    {
        public:
            uint32 GetCreatureType() const override { return m_type; }

            void BeOfType(uint32 type) { m_type = type; }

        private:
            uint32 m_type = CREATURE_TYPE_HUMANOID;
    };

    /// Puts a holder of `spellId` that holds nothing in `unit`'s holder map, the way an aura he holds stands there.
    void HoldAura(Unit& unit, uint32 spellId, HolderStorage& storage)
    {
        unit.GetSpellAuraHolderMap().insert(std::make_pair(spellId, &EmptyHolder(storage)));
    }

    /// Whether Holy Wrath's pre-hit row keeps the stun (the second effect) on a unit of `type` hit by `paladin`.
    bool KeepsTheStun(SpellHandlerRegistry& registry, Unit& paladin, uint32 type)
    {
        TypedCreature victim;
        victim.Be(50249, 2);
        victim.BeOfType(type);
        SpellRowStorage storage;
        SpellEntry const& wrath = SpellRow(storage, HOLY_WRATH);
        uint32 effects = (1u << EFFECT_INDEX_0) | (1u << EFFECT_INDEX_1);
        {
            PreHitContext ctx(paladin, victim, wrath, NULL, &effects);
            CHECK(registry.Dispatch<PreHitHook>(HOLY_WRATH, ctx).IsContinue());
        }
        // The damage always stays.
        CHECK((effects & (1u << EFFECT_INDEX_0)) != 0);
        return (effects & (1u << EFFECT_INDEX_1)) != 0;
    }
}

TEST(PaladinHolyWrath_TheFileHoldsItsFourRowsInTheGameAndTheGolden)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Paladin::RegisterHolyWrath(registry), uint32(4));
    CHECK_EQ(registry.Count(), std::size_t(4));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(SelectTargetsHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(EffectValueHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(PreHitHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(AfterCastHook::Key), std::size_t(1));

    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(registry.Find<SelectTargetsHook>(HOLY_WRATH) != NULL);
    CHECK(registry.Find<EffectValueHook>(HOLY_WRATH) != NULL);
    CHECK(registry.Find<PreHitHook>(HOLY_WRATH) != NULL);
    CHECK(registry.Find<AfterCastHook>(HOLY_WRATH) != NULL);
    CHECK(game.Find<SelectTargetsHook>(HOLY_WRATH) == registry.Find<SelectTargetsHook>(HOLY_WRATH));
    CHECK(game.Find<EffectValueHook>(HOLY_WRATH) == registry.Find<EffectValueHook>(HOLY_WRATH));
    CHECK(game.Find<PreHitHook>(HOLY_WRATH) == registry.Find<PreHitHook>(HOLY_WRATH));
    CHECK(game.Find<AfterCastHook>(HOLY_WRATH) == registry.Find<AfterCastHook>(HOLY_WRATH));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(SelectTargetsHook::Key), HOLY_WRATH)));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(EffectValueHook::Key), HOLY_WRATH)));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(PreHitHook::Key), HOLY_WRATH)));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AfterCastHook::Key), HOLY_WRATH)));

    // The glyph holds no row.
    CHECK(registry.Find<PreHitHook>(GLYPH_OF_HOLY_WRATH) == NULL);
}

TEST(PaladinHolyWrath_EachOfOneToFiveTargetsTakesTheBaseAndTheSpellPowerShareDivided)
{
    // A base of 1000 and 1000 Holy spell power: 0.61 x 1000 is 610, 1610 whole.
    CHECK_EQ(Paladin::HolyWrathShare(1000, 1000, 1), 1610);
    CHECK_EQ(Paladin::HolyWrathShare(1000, 1000, 2), 805);
    CHECK_EQ(Paladin::HolyWrathShare(1000, 1000, 3), 536);
    CHECK_EQ(Paladin::HolyWrathShare(1000, 1000, 4), 402);
    CHECK_EQ(Paladin::HolyWrathShare(1000, 1000, 5), 322);

    // No target counted (a value read outside a cast) takes the whole, as one does.
    CHECK_EQ(Paladin::HolyWrathShare(1000, 1000, 0), 1610);

    // The share is of the spell power alone: no spell power, the base divided; a spell power below 0 counts as 0.
    CHECK_EQ(Paladin::HolyWrathShare(1000, 0, 4), 250);
    CHECK_EQ(Paladin::HolyWrathShare(1000, -300, 4), 250);

    // The share is cut once, on the spell power part: 0.61 x 4321 is 2635.8, 2635.
    CHECK_EQ(Paladin::HolyWrathShare(0, 4321, 1), 2635);
}

TEST(PaladinHolyWrath_TheStunTakesDemonsAndUndeadAndWithTheGlyphDragonkinAndElementalsToo)
{
    for (uint32 type : { uint32(CREATURE_TYPE_DEMON), uint32(CREATURE_TYPE_UNDEAD) })
    {
        CHECK(Paladin::HolyWrathStuns(type, false));
        CHECK(Paladin::HolyWrathStuns(type, true));
    }
    for (uint32 type : { uint32(CREATURE_TYPE_DRAGONKIN), uint32(CREATURE_TYPE_ELEMENTAL) })
    {
        CHECK(!Paladin::HolyWrathStuns(type, false));
        CHECK(Paladin::HolyWrathStuns(type, true));
    }
    for (uint32 type : { uint32(CREATURE_TYPE_BEAST), uint32(CREATURE_TYPE_GIANT), uint32(CREATURE_TYPE_HUMANOID),
                         uint32(CREATURE_TYPE_CRITTER), uint32(CREATURE_TYPE_MECHANICAL),
                         uint32(CREATURE_TYPE_NOT_SPECIFIED), uint32(CREATURE_TYPE_TOTEM), 0u })
    {
        CHECK(!Paladin::HolyWrathStuns(type, false));
        CHECK(!Paladin::HolyWrathStuns(type, true));
    }
}

TEST(PaladinHolyWrath_TheDivisorCountsEveryCreatureTypeButACritter)
{
    // patch 4.0.6: critters no longer count in the split
    CHECK(!Paladin::HolyWrathCountsType(CREATURE_TYPE_CRITTER));
    for (uint32 type : { uint32(CREATURE_TYPE_BEAST), uint32(CREATURE_TYPE_DRAGONKIN), uint32(CREATURE_TYPE_DEMON),
                         uint32(CREATURE_TYPE_ELEMENTAL), uint32(CREATURE_TYPE_GIANT), uint32(CREATURE_TYPE_UNDEAD),
                         uint32(CREATURE_TYPE_HUMANOID), uint32(CREATURE_TYPE_MECHANICAL),
                         uint32(CREATURE_TYPE_NOT_SPECIFIED), uint32(CREATURE_TYPE_TOTEM), 0u })
    {
        CHECK(Paladin::HolyWrathCountsType(type));
    }
}

TEST(PaladinHolyWrath_ThePreHitRowKeepsTheStunOnTheTypesTheTextNamesAndTakesItOffAnyOther)
{
    SpellHandlerRegistry registry;
    Paladin::RegisterHolyWrath(registry);
    TypedCreature paladin;
    paladin.Be(50249, 3);

    // Without the glyph: Demon and Undead keep the stun, the rest lose it (a player is a Humanoid).
    CHECK(KeepsTheStun(registry, paladin, CREATURE_TYPE_DEMON));
    CHECK(KeepsTheStun(registry, paladin, CREATURE_TYPE_UNDEAD));
    CHECK(!KeepsTheStun(registry, paladin, CREATURE_TYPE_DRAGONKIN));
    CHECK(!KeepsTheStun(registry, paladin, CREATURE_TYPE_ELEMENTAL));
    CHECK(!KeepsTheStun(registry, paladin, CREATURE_TYPE_HUMANOID));
    CHECK(!KeepsTheStun(registry, paladin, CREATURE_TYPE_BEAST));

    // With the glyph on the paladin: Dragonkin and Elementals keep it too.
    HolderStorage glyphStorage;
    HoldAura(paladin, GLYPH_OF_HOLY_WRATH, glyphStorage);
    CHECK(KeepsTheStun(registry, paladin, CREATURE_TYPE_DEMON));
    CHECK(KeepsTheStun(registry, paladin, CREATURE_TYPE_UNDEAD));
    CHECK(KeepsTheStun(registry, paladin, CREATURE_TYPE_DRAGONKIN));
    CHECK(KeepsTheStun(registry, paladin, CREATURE_TYPE_ELEMENTAL));
    CHECK(!KeepsTheStun(registry, paladin, CREATURE_TYPE_HUMANOID));
    CHECK(!KeepsTheStun(registry, paladin, CREATURE_TYPE_BEAST));
}

TEST(PaladinHolyWrath_TheValueRowTakesTheShareOfTheFirstEffectAlone)
{
    SpellHandlerRegistry registry;
    Paladin::RegisterHolyWrath(registry);
    TypedCreature paladin;
    paladin.Be(50249, 3);
    SpellRowStorage storage;
    SpellEntry const& wrath = SpellRow(storage, HOLY_WRATH);

    // A context built outside a cast counts one target, and a bare caster holds no spell power: the value stays.
    int32 value = 1000;
    EffectValueContext first(paladin, NULL, wrath, EFFECT_INDEX_0, value);
    CHECK(registry.Dispatch<EffectValueHook>(HOLY_WRATH, first).IsContinue());
    CHECK_EQ(value, 1000);

    // The second effect, the stun, is left as it is.
    value = 0;
    EffectValueContext second(paladin, NULL, wrath, EFFECT_INDEX_1, value);
    CHECK(registry.Dispatch<EffectValueHook>(HOLY_WRATH, second).IsContinue());
    CHECK_EQ(value, 0);
}

TEST(PaladinHolyWrath_TheTargetRowGoesOnAndLeavesTheEnginesList)
{
    SpellHandlerRegistry registry;
    Paladin::RegisterHolyWrath(registry);
    TypedCreature paladin;
    paladin.Be(50249, 3);
    SpellRowStorage storage;
    SpellEntry const& wrath = SpellRow(storage, HOLY_WRATH);

    // The list holds a null entry and the caster himself (the units no line of sight test is asked of): the row counts
    // and goes on, the list and the cut after it as the engine had them.
    std::list<Unit*> targets = { NULL, &paladin };
    uint32 maxTargets = 0;
    SelectTargetsContext first(paladin, wrath, EFFECT_INDEX_0, TARGET_ALL_ENEMY_IN_AREA, targets, maxTargets);
    CHECK(registry.Dispatch<SelectTargetsHook>(HOLY_WRATH, first).IsContinue());
    CHECK_EQ(targets.size(), std::size_t(2));
    CHECK_EQ(maxTargets, uint32(0));

    // The effect's other target (the caster's own point) holds no unit, and the second effect's list is the first's
    // (the engine fills it once): the row asks nothing of either.
    SelectTargetsContext point(paladin, wrath, EFFECT_INDEX_0, 0, targets, maxTargets);
    CHECK(registry.Dispatch<SelectTargetsHook>(HOLY_WRATH, point).IsContinue());
    CHECK_EQ(targets.size(), std::size_t(2));
    SelectTargetsContext second(paladin, wrath, EFFECT_INDEX_1, TARGET_ALL_ENEMY_IN_AREA, targets, maxTargets);
    CHECK(registry.Dispatch<SelectTargetsHook>(HOLY_WRATH, second).IsContinue());
    CHECK_EQ(targets.size(), std::size_t(2));
}

TEST(PaladinHolyWrath_TheTargetRowWritesTheCountAndTheValueRowDividesByIt)
{
    SpellHandlerRegistry registry;
    Paladin::RegisterHolyWrath(registry);
    TypedCreature paladin;
    paladin.Be(50249, 3);
    SpellRowStorage storage;
    SpellEntry const& wrath = SpellRow(storage, HOLY_WRATH);

    // The area fill's list holding the caster alone (the unit no line of sight test is asked of) writes 1; a null entry
    // is not a unit and is not counted; an empty list writes 0.
    int32 word = 99;
    uint32 maxTargets = 0;
    {
        std::list<Unit*> alone = { &paladin };
        SelectTargetsContext ctx(paladin, wrath, EFFECT_INDEX_0, TARGET_ALL_ENEMY_IN_AREA, alone, maxTargets, NULL,
                                 NULL, 0.0f, &word);
        CHECK(registry.Dispatch<SelectTargetsHook>(HOLY_WRATH, ctx).IsContinue());
        CHECK_EQ(word, 1);
    }
    {
        std::list<Unit*> withNull = { NULL, &paladin, NULL };
        SelectTargetsContext ctx(paladin, wrath, EFFECT_INDEX_0, TARGET_ALL_ENEMY_IN_AREA, withNull, maxTargets, NULL,
                                 NULL, 0.0f, &word);
        CHECK(registry.Dispatch<SelectTargetsHook>(HOLY_WRATH, ctx).IsContinue());
        CHECK_EQ(word, 1);
    }
    {
        std::list<Unit*> none;
        SelectTargetsContext ctx(paladin, wrath, EFFECT_INDEX_0, TARGET_ALL_ENEMY_IN_AREA, none, maxTargets, NULL, NULL,
                                 0.0f, &word);
        CHECK(registry.Dispatch<SelectTargetsHook>(HOLY_WRATH, ctx).IsContinue());
        CHECK_EQ(word, 0);
    }

    // The effect's other target (the caster's own point) and the second effect leave the word as it is.
    {
        word = 7;
        std::list<Unit*> alone = { &paladin };
        SelectTargetsContext point(paladin, wrath, EFFECT_INDEX_0, 0, alone, maxTargets, NULL, NULL, 0.0f, &word);
        CHECK(registry.Dispatch<SelectTargetsHook>(HOLY_WRATH, point).IsContinue());
        CHECK_EQ(word, 7);
        SelectTargetsContext second(paladin, wrath, EFFECT_INDEX_1, TARGET_ALL_ENEMY_IN_AREA, alone, maxTargets, NULL,
                                    NULL, 0.0f, &word);
        CHECK(registry.Dispatch<SelectTargetsHook>(HOLY_WRATH, second).IsContinue());
        CHECK_EQ(word, 7);
    }

    // A critter in the list is not counted and is left in it (the engine still hits it): a list of critters writes 0
    // (their line of sight is never asked: the type is read first), and the caster beside them counts 1.
    {
        TypedCreature critter;
        critter.Be(50249, 4);
        critter.BeOfType(CREATURE_TYPE_CRITTER);
        TypedCreature second;
        second.Be(50249, 5);
        second.BeOfType(CREATURE_TYPE_CRITTER);
        word = 99;
        std::list<Unit*> critters = { &critter, &second };
        SelectTargetsContext ctx(paladin, wrath, EFFECT_INDEX_0, TARGET_ALL_ENEMY_IN_AREA, critters, maxTargets, NULL,
                                 NULL, 0.0f, &word);
        CHECK(registry.Dispatch<SelectTargetsHook>(HOLY_WRATH, ctx).IsContinue());
        CHECK_EQ(word, 0);
        CHECK_EQ(critters.size(), std::size_t(2));

        word = 99;
        std::list<Unit*> withCaster = { &critter, &paladin, &second };
        SelectTargetsContext beside(paladin, wrath, EFFECT_INDEX_0, TARGET_ALL_ENEMY_IN_AREA, withCaster, maxTargets,
                                    NULL, NULL, 0.0f, &word);
        CHECK(registry.Dispatch<SelectTargetsHook>(HOLY_WRATH, beside).IsContinue());
        CHECK_EQ(word, 1);
        CHECK_EQ(withCaster.size(), std::size_t(3));
    }

    // The value of 1000 (a bare caster holds no spell power) divided by the word the cast holds, one to five targets:
    // 1000, 500, 333, 250, 200; no word (0) counts one.
    int32 const wanted[] = { 1000, 1000, 500, 333, 250, 200 };
    for (int32 count = 0; count <= 5; ++count)
    {
        int32 held = count;
        int32 value = 1000;
        EffectValueContext ctx(paladin, NULL, wrath, EFFECT_INDEX_0, value, NULL, &held);
        CHECK(registry.Dispatch<EffectValueHook>(HOLY_WRATH, ctx).IsContinue());
        CHECK_EQ(value, wanted[count]);
        CHECK_EQ(held, count);
    }
}
