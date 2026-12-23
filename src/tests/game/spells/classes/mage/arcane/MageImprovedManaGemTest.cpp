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

/// Tests of the mage's Improved Mana Gem, the script of spells/classes/mage/arcane/ImprovedManaGem.cpp:
/// its leaves and its rows at the hooks it registers them on, as the client's data holds the spells
/// they name.

#include "support/TestHarness.h"
#include "spells/classes/mage/Mage.h"
#include "spells/classes/mage/arcane/ImprovedManaGem.h"
#include "game/spells/classes/mage/MageTestHelpers.h"
#include "spells/hooks/AfterCastHook.h"

#include <cstddef>

using namespace MageTests;

TEST(MageScripts_ImprovedManaGemGivesTheRanksPercentOfMaximumMana)
{
    // The leaf: the rank's percent of the maximum mana, truncated; nothing for a percent of 0 or less.
    CHECK_EQ(Mage::ImprovedManaGemAmount(100000, 2), int32(2000));
    CHECK_EQ(Mage::ImprovedManaGemAmount(100000, 1), int32(1000));
    CHECK_EQ(Mage::ImprovedManaGemAmount(99999, 2), int32(1999));
    CHECK_EQ(Mage::ImprovedManaGemAmount(49, 2), int32(0));
    CHECK_EQ(Mage::ImprovedManaGemAmount(0, 2), int32(0));
    CHECK_EQ(Mage::ImprovedManaGemAmount(100000, 0), int32(0));
    CHECK_EQ(Mage::ImprovedManaGemAmount(100000, -2), int32(0));
    CHECK_EQ(Mage::ImprovedManaGemAmount(4294967295u, 2), int32(85899345));

    // The script stands for Replenish Mana at the after-cast hook, in the game's table too; the talent's ranks, its
    // buff and Conjure Mana Gem hold no after-cast row. A Mana Gem's cast by a caster without the talent, and by one
    // whose rank's holder holds no aura, casts nothing. A smoke case: Energy Cloak's cast and a cast from no item of
    // that caster cast nothing too, but the rank's empty holder gives a percent of 0 and the test's store holds no
    // 83098, so these cases cannot tell the item check from none; the next test's leaf and scenario 1106 pin it.
    SpellHandlerRegistry registry;
    RegisterMageScripts(registry);
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CheckRowsInTheGame<AfterCastHook>(registry, REPLENISH_MANA_IDS);
    for (uint32 spellId : { 31584u, 31585u, 83098u, 759u })
    {
        CHECK(game.Find<AfterCastHook>(spellId) == NULL);
    }
    BareCreature caster;
    SpellRowStorage row;
    SpellEntry const& replenishMana = SpellRow(row, 5405);
    AfterCastContext noTalent(caster, replenishMana, 0, NULL, false, 0.0f, 0.0f, 0.0f, 36799);
    CHECK(registry.Dispatch<AfterCastHook>(5405, noTalent).IsContinue());
    HolderStorage talentStorage;
    caster.HoldAura(31585, EmptyHolder(talentStorage));
    AfterCastContext emptyRank(caster, replenishMana, 0, NULL, false, 0.0f, 0.0f, 0.0f, 36799);
    CHECK(registry.Dispatch<AfterCastHook>(5405, emptyRank).IsContinue());
    for (uint32 itemEntry : { 9397u, 0u })
    {
        AfterCastContext notAGem(caster, replenishMana, 0, NULL, false, 0.0f, 0.0f, 0.0f, itemEntry);
        CHECK(registry.Dispatch<AfterCastHook>(5405, notAGem).IsContinue());
    }
    CHECK(!caster.Auras().HasAura(83098));
    CHECK_EQ(caster.Auras().GetSpellAuraHolderMap().size(), std::size_t(1));
}

TEST(MageScripts_ImprovedManaGemComesFromTheManaGemsAlone)
{
    // "Mana gained from your Mana Gem": the Mana Gem and the six older conjured gems of its cooldown category, the
    // items of the 15595 client that cast Replenish Mana (5405) besides Energy Cloak.
    for (uint32 itemEntry : { 36799u, 5514u, 5513u, 8007u, 8008u, 22044u, 33312u })
    {
        CHECK(Mage::IsManaGem(itemEntry));
    }

    // Energy Cloak, a rare cloak whose use casts 5405 too, a cast from no item, a Healthstone (5512) and a Conjured
    // Mana Strudel (43523), a conjured item that restores mana with another spell.
    for (uint32 itemEntry : { 9397u, 0u, 5512u, 43523u })
    {
        CHECK(!Mage::IsManaGem(itemEntry));
    }
}
