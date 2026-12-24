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

/// Tests of spells/classes/paladin/holy/Daybreak.cpp: the file registers no row (the gain is the database's, the spend
/// is called by Holy Shock's after-cast row), the game holds no row on the talent or its aura, Holy Shock's after-cast
/// row runs the spend, and the spend leaves a paladin who holds no Daybreak as he was. The gain, the spend of a held
/// aura and the cooldown it takes away are scenario 2106's: an aura holder and a cooldown need a map.

#include "support/TestHarness.h"
#include "spells/classes/paladin/holy/Daybreak.h"
#include "game/spells/classes/paladin/PaladinTestHelpers.h"
#include "spells/hooks/AfterCastHook.h"
#include "spells/hooks/AuraAmountHook.h"
#include "spells/hooks/OnProcHook.h"

#include <cstddef>

using namespace PaladinTests;

namespace
{
    uint32 const kHolyShock = 20473;
}

TEST(PaladinDaybreak_TheFileRegistersNoRowAndTheGameHoldsNoneOfTheTalent)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Paladin::RegisterDaybreak(registry), uint32(0));
    CHECK_EQ(registry.Count(), std::size_t(0));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));

    CHECK_EQ(Paladin::DAYBREAK_AURA, uint32(88819));
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    for (uint32 spellId : { 88819u, 88820u, 88821u })
    {
        CHECK(game.Find<AfterCastHook>(spellId) == NULL);
        CHECK(game.Find<AuraAmountHook>(spellId) == NULL);
        CHECK(game.Find<OnProcHook>(spellId) == NULL);
    }
}

TEST(PaladinDaybreak_HolyShocksAfterCastRowRunsTheSpendAndLeavesAPaladinWithNoDaybreakAsHeWas)
{
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    REQUIRE(game.Find<AfterCastHook>(kHolyShock) != NULL);

    BareCreature paladin;
    paladin.Be(50249, 2);
    BareCreature camel;
    camel.Be(50249, 3);
    SpellRowStorage storage;

    AfterCastContext ctx(paladin, SpellRow(storage, kHolyShock), 1, &camel, false, 0.0f, 0.0f, 0.0f, 0);
    Paladin::SpendDaybreak(ctx);
    CHECK(paladin.Auras().GetSpellAuraHolderMap().empty());

    AfterCastContext row(paladin, SpellRow(storage, kHolyShock), 0, &camel, false, 0.0f, 0.0f, 0.0f, 0);
    CHECK(game.Dispatch<AfterCastHook>(kHolyShock, row).IsContinue());
    CHECK(paladin.Auras().GetSpellAuraHolderMap().empty());
    CHECK(camel.Auras().GetSpellAuraHolderMap().empty());
}
