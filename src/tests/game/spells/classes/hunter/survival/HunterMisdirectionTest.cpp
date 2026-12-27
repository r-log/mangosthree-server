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

#include "support/TestHarness.h"
#include "spells/classes/hunter/survival/Misdirection.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/AuraRemoveHook.h"
#include "spells/hooks/OnProcHook.h"
#include "support/SpellHandlerGolden.h"

#include <utility>

TEST(HunterMisdirection_TheFileHoldsItsRowsInTheGameAndTheGolden)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Hunter::RegisterMisdirection(registry), uint32(4));
    CHECK_EQ(registry.Count(), std::size_t(4));

    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(registry.Find<AuraApplyHook>(34477) != NULL);
    CHECK(game.Find<AuraApplyHook>(34477) == registry.Find<AuraApplyHook>(34477));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AuraApplyHook::Key), uint32(34477))));
    CHECK(registry.Find<OnProcHook>(34477) != NULL);
    CHECK(game.Find<OnProcHook>(34477) == registry.Find<OnProcHook>(34477));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(OnProcHook::Key), uint32(34477))));
    for (uint32 spellId : { 34477u, 35079u })
    {
        CHECK(registry.Find<AuraRemoveHook>(spellId) != NULL);
        CHECK(game.Find<AuraRemoveHook>(spellId) == registry.Find<AuraRemoveHook>(spellId));
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AuraRemoveHook::Key), spellId)));
    }
}

TEST(HunterMisdirection_TheGlyphReadiesOnlyASpentMisdirectionOnThePet)
{
    CHECK(Hunter::GlyphReadiesMisdirection(AURA_REMOVE_BY_DEFAULT, false, true, true));
    CHECK(!Hunter::GlyphReadiesMisdirection(AURA_REMOVE_BY_DEFAULT, true, true, true));
    CHECK(!Hunter::GlyphReadiesMisdirection(AURA_REMOVE_BY_DEFAULT, false, false, true));
    CHECK(!Hunter::GlyphReadiesMisdirection(AURA_REMOVE_BY_DEFAULT, false, true, false));
    CHECK(!Hunter::GlyphReadiesMisdirection(AURA_REMOVE_BY_CANCEL, false, true, true));
    CHECK(!Hunter::GlyphReadiesMisdirection(AURA_REMOVE_BY_EXPIRE, false, true, true));
}
