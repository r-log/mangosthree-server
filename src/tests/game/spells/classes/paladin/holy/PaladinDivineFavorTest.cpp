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

/// Tests of spells/classes/paladin/holy/DivineFavor.cpp: the one after-cast row on Divine Favor (31842), in the game's
/// table and the golden, the ids the file names, and what the row does for a caster without the Holy tier 10 set bonus
/// (nothing). The cast of Divine Illumination for a caster with it is scenario 2153's.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "spells/classes/paladin/holy/DivineFavor.h"
#include "game/spells/classes/paladin/PaladinTestHelpers.h"
#include "spells/hooks/AfterCastHook.h"
#include "entities/unit/UnitAuras.h"

#include <cstddef>
#include <utility>

using namespace PaladinTests;

namespace
{
    // Divine Favor, the set bonus and the aura it gives (Spell.dbc).
    uint32 const kDivineFavor = 31842;
    uint32 const kSetBonus = 70755;
    uint32 const kDivineIllumination = 71166;
}

TEST(PaladinDivineFavor_TheRowIsInTheGameAndTheGolden)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Paladin::RegisterDivineFavor(registry), uint32(1));
    CHECK_EQ(registry.Count(), std::size_t(1));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(AfterCastHook::Key), std::size_t(1));
    CHECK(registry.Find<AfterCastHook>(kDivineFavor) != NULL);

    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(game.Find<AfterCastHook>(kDivineFavor) == registry.Find<AfterCastHook>(kDivineFavor));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AfterCastHook::Key), kDivineFavor)));

    // The set bonus and the aura hold no row: the row is Divine Favor's alone.
    CHECK(game.Find<AfterCastHook>(kSetBonus) == NULL);
    CHECK(game.Find<AfterCastHook>(kDivineIllumination) == NULL);
}

TEST(PaladinDivineFavor_TheFileNamesTheSpellTheBonusAndTheAura)
{
    CHECK_EQ(Paladin::DIVINE_FAVOR, kDivineFavor);
    CHECK_EQ(Paladin::T10_HOLY_TWO_PIECE, kSetBonus);
    CHECK_EQ(Paladin::DIVINE_ILLUMINATION, kDivineIllumination);
}

TEST(PaladinDivineFavor_ACasterWithoutTheSetBonusCastsNothing)
{
    SpellHandlerRegistry registry;
    Paladin::RegisterDivineFavor(registry);

    BareCreature caster;
    caster.Be(50249, 8);
    SpellRowStorage row;
    AfterCastContext ctx(caster, SpellRow(row, kDivineFavor), 0, NULL, false, 0.0f, 0.0f, 0.0f, 0);
    CHECK(registry.Dispatch<AfterCastHook>(kDivineFavor, ctx).IsContinue());
    CHECK(caster.Auras().GetSpellAuraHolderMap().empty());
}
