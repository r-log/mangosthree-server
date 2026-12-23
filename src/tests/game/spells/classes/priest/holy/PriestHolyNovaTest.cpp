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

/// Tests of priest/holy/HolyNova.cpp: the one after-cast row it registers on Holy Nova (15237), in the game's table
/// too and on no other spell, and the exit of its body that casts nothing: a context built with no cast behind it. The
/// heal's landing at the cast's own targets (23455) needs a map: scenario 1522 records it in play. The script runs on a
/// bare Creature (update fields allocated; no world, map, template or AI).

#include "support/TestHarness.h"
#include "spells/classes/priest/holy/HolyNova.h"
#include "spells/hooks/AfterCastHook.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "game/spells/classes/priest/PriestTestHelpers.h"

#include <cstddef>

using namespace PriestTests;

namespace
{
    uint32 const HOLY_NOVA = 15237;
    uint32 const HOLY_NOVA_HEAL = 23455;
}

TEST(PriestHolyNova_TheFileHoldsOneAfterCastRowOnHolyNovaInTheGameToo)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Priest::RegisterHolyNova(registry), uint32(1));
    CHECK_EQ(registry.Count(), std::size_t(1));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(AfterCastHook::Key), std::size_t(1));
    CHECK(registry.Find<AfterCastHook>(HOLY_NOVA) != NULL);
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(game.Find<AfterCastHook>(HOLY_NOVA) == registry.Find<AfterCastHook>(HOLY_NOVA));

    // The heal it casts holds no row of its own, nor does Prayer of Mending's cast hold this one.
    CHECK(registry.Find<AfterCastHook>(HOLY_NOVA_HEAL) == NULL);
    CHECK(registry.Find<AfterCastHook>(33076) == NULL);
}

TEST(PriestHolyNova_AContextWithNoCastBehindItCastsNothing)
{
    SpellHandlerRegistry registry;
    Priest::RegisterHolyNova(registry);
    BareCreature priest;
    SpellRowStorage row;
    AfterCastContext ctx(priest, SpellRow(row, HOLY_NOVA), 0, NULL, false, 0.0f, 0.0f, 0.0f, 0);
    CHECK(registry.Dispatch<AfterCastHook>(HOLY_NOVA, ctx).IsContinue());
    CHECK(priest.Auras().GetSpellAuraHolderMap().empty());
}
