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

/// Tests of the mage's Ice Block, the script of spells/classes/mage/frost/IceBlock.cpp:
/// its leaves and its rows at the hooks it registers them on, as the client's data holds the spells
/// they name.

#include "TestHarness.h"
#include "spells/classes/mage/Mage.h"
#include "spells/mage/MageTestHelpers.h"
#include "spells/handlers/UnitAuraProcHandlerHandlers.h"

#include <cstddef>
#include <ctime>
#include <vector>

using namespace MageTests;

TEST(MageScripts_GlyphOfIceBlockEndsFrostNovasCooldownWhenIceBlockGoesOff)
{
    uint32 const kIceBlock = 45438;
    uint32 const kGlyphOfIceBlock = 56372;
    uint32 const kFrostNova = 122;
    uint32 const kFrostNovaCategory = 35;

    // Ice Block's script runs at the launch hook alone, on this table and the game's; the glyph holds no row.
    SpellHandlerRegistry registry;
    RegisterMageScripts(registry);
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(registry.Find<LaunchHook>(kIceBlock) != NULL);
    CHECK(game.Find<LaunchHook>(kIceBlock) == registry.Find<LaunchHook>(kIceBlock));
    CHECK(game.Find<AfterCastHook>(kIceBlock) == NULL);
    CHECK(game.Find<CastStartHook>(kIceBlock) == NULL);
    CHECK(game.Find<DummyAuraProcMageSite>(kGlyphOfIceBlock) == NULL);
    CHECK(game.Find<OnProcHook>(kGlyphOfIceBlock) == NULL);

    // A player whose Frost Nova (122), of category 35, is on cooldown; what his cooldown sink is told is kept.
    SpellCategorySet& category = sSpellCategoryStore[kFrostNovaCategory];
    bool const added = category.insert(kFrostNova).second;
    WorldSession session(1, "iceblock", nullptr, nullptr, SEC_PLAYER, EXPANSION_CATA, 0, LOCALE_enUS, BigNumber());
    SessionPlayer mage(session);
    static std::vector<uint32> s_cleared;
    s_cleared.clear();
    CooldownSinks sinks;
    sinks.cleared = [](CooldownsClearedFact const& fact)
    {
        s_cleared.insert(s_cleared.end(), fact.spellIds.begin(), fact.spellIds.end());
    };
    mage.SetCooldownSinks(sinks);
    time_t const now = time(NULL);
    mage.GetSpellCooldownMgr().AddSpellCooldown(kFrostNova, 0, now + 20);
    CHECK(mage.GetSpellCooldownMgr().HasSpellCooldown(kFrostNova, now));
    SpellRowStorage row;

    // Without the glyph, Ice Block's launch leaves the cooldown and tells the client nothing.
    LaunchContext bare(mage, SpellRow(row, kIceBlock), 0);
    CHECK(registry.Dispatch<LaunchHook>(kIceBlock, bare).IsContinue());
    CHECK(mage.GetSpellCooldownMgr().HasSpellCooldown(kFrostNova, now));
    CHECK(s_cleared.empty());

    // With the glyph, it ends the cooldown and tells the client.
    HolderStorage glyphStorage;
    mage.HoldAura(kGlyphOfIceBlock, EmptyHolder(glyphStorage));
    LaunchContext glyphed(mage, SpellRow(row, kIceBlock), 0);
    CHECK(registry.Dispatch<LaunchHook>(kIceBlock, glyphed).IsContinue());
    CHECK(!mage.GetSpellCooldownMgr().HasSpellCooldown(kFrostNova, now));
    CHECK_EQ(s_cleared.size(), std::size_t(1));
    CHECK(!s_cleared.empty() && s_cleared[0] == kFrostNova);

    if (added)
    {
        category.erase(kFrostNova);
        if (category.empty())
        {
            sSpellCategoryStore.erase(kFrostNovaCategory);
        }
    }
}
