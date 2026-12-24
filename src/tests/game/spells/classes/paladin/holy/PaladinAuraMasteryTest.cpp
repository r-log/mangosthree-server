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

/// Tests of spells/classes/paladin/holy/AuraMastery.cpp: the twelve rows it registers (an apply row and a remove row on
/// each of the five paladin auras and on Aura Mastery), their place in the game's table and the golden, the ids the
/// file names, and what the rows do for an aura that is not a paladin's own on himself (nothing: the holder of a party
/// member has another caster). The casts a paladin's own aura makes are scenarios 2150 to 2152's.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "spells/classes/paladin/holy/AuraMastery.h"
#include "game/spells/classes/paladin/PaladinTestHelpers.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/AuraRemoveHook.h"
#include "entities/unit/UnitAuras.h"

#include <cstddef>
#include <iterator>
#include <utility>

using namespace PaladinTests;

namespace
{
    // The five paladin auras and Aura Mastery (Spell.dbc), the immunity aura and the three placeholders.
    uint32 const kAuras[5] = { 465, 7294, 19746, 19891, 32223 };
    uint32 const kAuraMastery = 31821;
    uint32 const kImmunity = 64364;
    uint32 const kOverflows[3] = { 63531, 63510, 63514 };
}

TEST(PaladinAuraMastery_TheTwelveRowsAreInTheGameAndTheGolden)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Paladin::RegisterAuraMastery(registry), uint32(12));
    CHECK_EQ(registry.Count(), std::size_t(12));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(AuraApplyHook::Key), std::size_t(6));
    CHECK_EQ(registry.CountAt(AuraRemoveHook::Key), std::size_t(6));

    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    for (uint32 spellId : kAuras)
    {
        CHECK(registry.Find<AuraApplyHook>(spellId) != NULL);
        CHECK(registry.Find<AuraRemoveHook>(spellId) != NULL);
        CHECK(game.Find<AuraApplyHook>(spellId) == registry.Find<AuraApplyHook>(spellId));
        CHECK(game.Find<AuraRemoveHook>(spellId) == registry.Find<AuraRemoveHook>(spellId));
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AuraApplyHook::Key), spellId)));
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AuraRemoveHook::Key), spellId)));
    }
    CHECK(registry.Find<AuraApplyHook>(kAuraMastery) != NULL);
    CHECK(registry.Find<AuraRemoveHook>(kAuraMastery) != NULL);
    CHECK(game.Find<AuraApplyHook>(kAuraMastery) == registry.Find<AuraApplyHook>(kAuraMastery));
    CHECK(game.Find<AuraRemoveHook>(kAuraMastery) == registry.Find<AuraRemoveHook>(kAuraMastery));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AuraApplyHook::Key), kAuraMastery)));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AuraRemoveHook::Key), kAuraMastery)));

    // The immunity aura and the placeholders are cast and taken off by these rows and hold none of their own.
    CHECK(game.Find<AuraApplyHook>(kImmunity) == NULL);
    CHECK(game.Find<AuraRemoveHook>(kImmunity) == NULL);
    for (uint32 spellId : kOverflows)
    {
        CHECK(game.Find<AuraApplyHook>(spellId) == NULL);
        CHECK(game.Find<AuraRemoveHook>(spellId) == NULL);
    }
}

TEST(PaladinAuraMastery_TheFileNamesTheFiveAurasTheImmunityAndTheThreePlaceholdersInTheirOrder)
{
    CHECK_EQ(std::size(Paladin::PALADIN_AURAS), std::size_t(5));
    for (std::size_t i = 0; i < 5; ++i)
    {
        CHECK_EQ(Paladin::PALADIN_AURAS[i], kAuras[i]);
    }
    CHECK_EQ(Paladin::CONCENTRATION_AURA, uint32(19746));
    CHECK_EQ(Paladin::AURA_MASTERY, kAuraMastery);
    CHECK_EQ(Paladin::AURA_MASTERY_IMMUNITY, kImmunity);
    CHECK_EQ(std::size(Paladin::AURA_OVERFLOWS), std::size_t(3));
    for (std::size_t i = 0; i < 3; ++i)
    {
        CHECK_EQ(Paladin::AURA_OVERFLOWS[i], kOverflows[i]);
    }
}

TEST(PaladinAuraMastery_TheImmunityStandsOnlyWithBothAuraMasteryAndConcentrationAura)
{
    CHECK(Paladin::AuraMasteryImmunityHolds(true, true));
    CHECK(!Paladin::AuraMasteryImmunityHolds(true, false));
    CHECK(!Paladin::AuraMasteryImmunityHolds(false, true));
    CHECK(!Paladin::AuraMasteryImmunityHolds(false, false));
}

TEST(PaladinAuraMastery_TheRowsDoNothingForAnAuraThatIsNotThePaladinsOwnOnHimself)
{
    SpellHandlerRegistry registry;
    Paladin::RegisterAuraMastery(registry);

    BareCreature unit;
    unit.Be(50249, 7);
    SpellRowStorage row;
    HolderStorage storage;
    // A holder with no caster: its guid is not the unit's, as a party member's area aura holder has the paladin's.
    SpellAuraHolder& holder = EmptyHolder(storage);

    for (uint32 spellId : { kAuras[0], kAuras[1], kAuras[2], kAuras[3], kAuras[4], kAuraMastery })
    {
        for (bool real : { false, true })
        {
            AuraApplyContext applied(unit, NULL, SpellRow(row, spellId), AuraHandle(holder), real);
            CHECK(registry.Dispatch<AuraApplyHook>(spellId, applied).IsContinue());
        }
        AuraRemoveContext removed(unit, NULL, SpellRow(row, spellId), AuraHandle(holder), AURA_REMOVE_BY_EXPIRE);
        CHECK(registry.Dispatch<AuraRemoveHook>(spellId, removed).IsContinue());
        CHECK(unit.Auras().GetSpellAuraHolderMap().empty());
    }
}
