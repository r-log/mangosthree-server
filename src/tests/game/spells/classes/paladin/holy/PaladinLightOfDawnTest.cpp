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

/// Tests of spells/classes/paladin/holy/LightOfDawn.cpp: the four rows it registers (select targets, effect value, done
/// and launch on 85222), in the game's table and the golden too, the places the heal has for others (5, less the
/// glyph's cut), what the effect-value row writes into the cast's word, what the done row makes of it, and what the
/// select-targets row does with no cast behind it (it makes no pick: the list is emptied and the cast's own target
/// dropped) and for the caster's own effect (it leaves the list alone). The heals in play are scenarios 2102 to 2105's.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "spells/classes/paladin/holy/LightOfDawn.h"
#include "spells/classes/paladin/holy/WordOfGlory.h"
#include "game/spells/classes/paladin/PaladinTestHelpers.h"
#include "spells/hooks/DamageDoneHook.h"
#include "spells/hooks/EffectValueHook.h"
#include "spells/hooks/LaunchHook.h"
#include "spells/hooks/SelectTargetsHook.h"

#include <cstddef>
#include <list>
#include <utility>

using namespace PaladinTests;

namespace
{
    uint32 const kLightOfDawn = 85222;

    /// The done multiplier the done row leaves from `done`, for a cast whose word holds `word` (no word at all when
    /// `withWord` is false).
    float DoneWith(SpellHandlerRegistry& registry, float done, int32 word, bool withWord)
    {
        BareCreature paladin;
        paladin.Be(50249, 3);
        BareCreature friendUnit;
        friendUnit.Be(50249, 2);
        SpellRowStorage storage;
        int32 castWord = word;
        DamageDoneContext ctx(paladin, friendUnit, SpellRow(storage, kLightOfDawn), HEAL, done,
                              withWord ? &castWord : NULL);
        CHECK(registry.Dispatch<DamageDoneHook>(kLightOfDawn, ctx).IsContinue());
        return done;
    }
}

TEST(PaladinLightOfDawn_TheFileHoldsItsFourRowsInTheGameAndTheGolden)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Paladin::RegisterLightOfDawn(registry), uint32(4));
    CHECK_EQ(registry.Count(), std::size_t(4));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(SelectTargetsHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(EffectValueHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(DamageDoneHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(LaunchHook::Key), std::size_t(1));

    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(registry.Find<SelectTargetsHook>(kLightOfDawn) != NULL);
    CHECK(registry.Find<EffectValueHook>(kLightOfDawn) != NULL);
    CHECK(registry.Find<DamageDoneHook>(kLightOfDawn) != NULL);
    CHECK(registry.Find<LaunchHook>(kLightOfDawn) != NULL);
    CHECK(game.Find<SelectTargetsHook>(kLightOfDawn) == registry.Find<SelectTargetsHook>(kLightOfDawn));
    CHECK(game.Find<EffectValueHook>(kLightOfDawn) == registry.Find<EffectValueHook>(kLightOfDawn));
    CHECK(game.Find<DamageDoneHook>(kLightOfDawn) == registry.Find<DamageDoneHook>(kLightOfDawn));
    CHECK(game.Find<LaunchHook>(kLightOfDawn) == registry.Find<LaunchHook>(kLightOfDawn));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(SelectTargetsHook::Key), kLightOfDawn)));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(EffectValueHook::Key), kLightOfDawn)));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(DamageDoneHook::Key), kLightOfDawn)));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(LaunchHook::Key), kLightOfDawn)));

    // The glyph holds no row: its +25 percent is an engine spell modifier, and the row reads its first effect
    CHECK(registry.Find<SelectTargetsHook>(54940) == NULL);
    CHECK(game.Find<DamageDoneHook>(54940) == NULL);
}

TEST(PaladinLightOfDawn_TheHealHasFiveOtherPlacesAndTheGlyphTakesItsCutOfThem)
{
    CHECK_EQ(Paladin::LightOfDawnOthers(0), uint32(5));
    CHECK_EQ(Paladin::LightOfDawnOthers(2), uint32(3));
    CHECK_EQ(Paladin::LightOfDawnOthers(5), uint32(0));
    CHECK_EQ(Paladin::LightOfDawnOthers(9), uint32(0));
    // a cut below zero takes nothing away
    CHECK_EQ(Paladin::LightOfDawnOthers(-3), uint32(5));
}

TEST(PaladinLightOfDawn_TheValueRowWritesTheChargesOfEitherEffectIntoTheCastsWord)
{
    SpellHandlerRegistry registry;
    Paladin::RegisterLightOfDawn(registry);
    for (SpellEffectIndex eff : { EFFECT_INDEX_0, EFFECT_INDEX_1 })
    {
        BareCreature paladin;
        paladin.Be(50249, 3);
        SpellRowStorage storage;
        int32 word = 0;
        int32 value = 1234;
        // a context built outside a cast spent no Holy Power: one charge
        EffectValueContext ctx(paladin, NULL, SpellRow(storage, kLightOfDawn), eff, value, NULL, &word);
        CHECK(registry.Dispatch<EffectValueHook>(kLightOfDawn, ctx).IsContinue());
        CHECK_EQ(word, 1);
        CHECK_EQ(value, 1234);
    }
}

TEST(PaladinLightOfDawn_TheDoneRowMultipliesTheDoneTotalByTheChargesOfTheWord)
{
    SpellHandlerRegistry registry;
    Paladin::RegisterLightOfDawn(registry);
    CHECK(DoneWith(registry, 1.25f, 1, true) == 1.25f);
    CHECK(DoneWith(registry, 1.25f, 2, true) == 2.5f);
    CHECK(DoneWith(registry, 1.25f, 3, true) == 3.75f);
    // a word that holds nothing and a call that passes none are one charge
    CHECK(DoneWith(registry, 1.25f, 0, true) == 1.25f);
    CHECK(DoneWith(registry, 1.25f, 3, false) == 1.25f);
}

TEST(PaladinLightOfDawn_TheTargetRowMakesNoPickWithNoCastAndLeavesTheCastersOwnEffectAlone)
{
    SpellHandlerRegistry registry;
    Paladin::RegisterLightOfDawn(registry);
    SpellRowStorage storage;
    BareCreature paladin;
    paladin.Be(50249, 3);
    BareCreature friendUnit;
    friendUnit.Be(50249, 2);

    // Effect 1 is the caster's own: the list stays as it was
    {
        std::list<Unit*> targets;
        targets.push_back(&paladin);
        uint32 maxTargets = 0;
        SelectTargetsContext own(paladin, SpellRow(storage, kLightOfDawn), EFFECT_INDEX_1, TARGET_SELF, targets,
                                 maxTargets, NULL, NULL, 0.0f, NULL);
        CHECK(registry.Dispatch<SelectTargetsHook>(kLightOfDawn, own).IsContinue());
        CHECK_EQ(targets.size(), std::size_t(1));
        CHECK_EQ(maxTargets, uint32(0));
    }

    // Effect 0 with no cast behind it: the engine's pick is not made, so nothing is kept; the cast's own target is
    // dropped, and the cut the engine makes after the row stays off
    {
        std::list<Unit*> targets;
        targets.push_back(&friendUnit);
        uint32 maxTargets = 0;
        SelectTargetsContext cone(paladin, SpellRow(storage, kLightOfDawn), EFFECT_INDEX_0,
                                  TARGET_FRIENDLY_FRONTAL_CONE, targets, maxTargets, &friendUnit, NULL, 30.0f, NULL);
        CHECK(registry.Dispatch<SelectTargetsHook>(kLightOfDawn, cone).IsContinue());
        CHECK(targets.empty());
        CHECK(cone.castTarget == NULL);
        CHECK_EQ(maxTargets, uint32(0));
    }
}

TEST(PaladinLightOfDawn_ThePlacesTakeTheCasterAndNoUnitTheTargetCheckWouldRefuse)
{
    SpellRowStorage storage;
    SpellEntry const& spell = SpellRow(storage, kLightOfDawn);
    BareCreature paladin;
    paladin.Be(50249, 3);
    BareCreature friendUnit;
    friendUnit.Be(50249, 2);

    // himself, always
    CHECK(Paladin::LightOfDawnCanTake(paladin, paladin, spell));
    // a unit in no world is in no line of sight (a unit test builds no map for one)
    CHECK(!Paladin::LightOfDawnCanTake(paladin, friendUnit, spell));
    // a unit that cannot be attacked, or cannot be selected, is refused before its sight is asked
    friendUnit.SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE);
    CHECK(!Paladin::LightOfDawnCanTake(paladin, friendUnit, spell));
    friendUnit.RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE);
    friendUnit.SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE);
    CHECK(!Paladin::LightOfDawnCanTake(paladin, friendUnit, spell));
}