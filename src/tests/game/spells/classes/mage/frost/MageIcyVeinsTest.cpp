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

/// Tests of the mage's Icy Veins, the script of spells/classes/mage/frost/IcyVeins.cpp:
/// its rows at the hooks it registers them on, and what its launch row leaves with and without Glyph of Icy Veins.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "spells/classes/mage/Mage.h"
#include "game/spells/classes/mage/MageTestHelpers.h"
#include "spells/hooks/AfterCastHook.h"
#include "spells/hooks/CastStartHook.h"
#include "spells/hooks/LaunchHook.h"

#include <cstddef>
#include <utility>

using namespace MageTests;

namespace
{
    const uint32 kIcyVeins = 12472;
    const uint32 kGlyphOfIcyVeins = 56374;

    // The test-only spell whose one aura the tests list under the cast-slow aura type, put into the stores once for the
    // rest of the run; no other test uses this id.
    const uint32 kListedCastSlowSpell = 94240;

    SpellEntry const* ListedCastSlowSpell()
    {
        static StoredAuras rows;
        return StoreAuras(rows, kListedCastSlowSpell, 1, -30);
    }
}

TEST(MageScripts_IcyVeinsRunsOnTheLaunchHookAlone)
{
    // The launch hook holds Icy Veins, in the game's table and the golden too, with a body of its own; the glyph holds
    // no row.
    SpellHandlerRegistry registry;
    RegisterMageScripts(registry);
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CheckRowsInTheGame<LaunchHook>(registry, ICY_VEINS_LAUNCH_IDS);
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(LaunchHook::Key), kIcyVeins)));
    CHECK(registry.Find<LaunchHook>(kIcyVeins) != registry.Find<LaunchHook>(45438));
    CHECK(game.Find<AfterCastHook>(kIcyVeins) == NULL);
    CHECK(game.Find<CastStartHook>(kIcyVeins) == NULL);
    CHECK(game.Find<LaunchHook>(kGlyphOfIcyVeins) == NULL);
}

TEST(MageScripts_IcyVeinsKeepsTheCastersSlowWithoutTheGlyphAndHisHastesWithIt)
{
    SpellHandlerRegistry registry;
    RegisterMageScripts(registry);
    SpellRowStorage row;

    // A slow of his casting speed (-30) is kept when he holds no Glyph of Icy Veins: the launch answers Continue and
    // takes nothing off him.
    BareCreature unglyphed;
    SpellAuraHolder* slow = HolderWithOneAura(ListedCastSlowSpell(), unglyphed, EFFECT_INDEX_0, -30);
    unglyphed.ListAura(SPELL_AURA_MOD_CASTING_SPEED_NOT_STACK, slow->GetAuraByEffectIndex(EFFECT_INDEX_0));
    LaunchContext bare(unglyphed, SpellRow(row, kIcyVeins), 0);
    CHECK(registry.Dispatch<LaunchHook>(kIcyVeins, bare).IsContinue());
    CHECK_EQ(unglyphed.Auras().GetAurasByType(SPELL_AURA_MOD_CASTING_SPEED_NOT_STACK).size(), std::size_t(1));
    delete slow;

    // With the glyph a casting speed of a positive amount (a haste, +30) is kept: only the slows go. The slows' removal
    // itself runs the engine's aura removal, which a bare creature cannot stand in for; scenarios 1023 and 1011 read it.
    BareCreature glyphed;
    HolderStorage glyphStorage;
    glyphed.HoldAura(kGlyphOfIcyVeins, EmptyHolder(glyphStorage));
    SpellAuraHolder* haste = HolderWithOneAura(ListedCastSlowSpell(), glyphed, EFFECT_INDEX_0, 30);
    glyphed.ListAura(SPELL_AURA_MOD_CASTING_SPEED_NOT_STACK, haste->GetAuraByEffectIndex(EFFECT_INDEX_0));
    LaunchContext launch(glyphed, SpellRow(row, kIcyVeins), 0);
    CHECK(registry.Dispatch<LaunchHook>(kIcyVeins, launch).IsContinue());
    CHECK_EQ(glyphed.Auras().GetAurasByType(SPELL_AURA_MOD_CASTING_SPEED_NOT_STACK).size(), std::size_t(1));
    CHECK(glyphed.Auras().HasAura(kGlyphOfIcyVeins));
    delete haste;
}
