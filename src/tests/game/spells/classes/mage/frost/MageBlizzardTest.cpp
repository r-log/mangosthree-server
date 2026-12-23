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

/// Tests of the mage's Blizzard, the script of spells/classes/mage/frost/Blizzard.cpp:
/// its leaves and its rows at the hooks it registers them on, as the client's data holds the spells
/// they name.

#include "support/TestHarness.h"
#include "spells/classes/mage/Mage.h"
#include "spells/classes/mage/frost/Blizzard.h"
#include "game/spells/classes/mage/MageTestHelpers.h"
#include "spells/hooks/AfterHitHook.h"

using namespace MageTests;

namespace
{
    uint32 const BLIZZARD_HIT_IDS[] = { 42208 };
}

TEST(MageScripts_IceShardsChillIsTheRanksOwn)
{
    // The two ranks' texts: "lowers the target's movement speed by $12484s1%" (11185) and "$12485s1%" (12487).
    CHECK_EQ(Mage::IceShardsChill(11185), uint32(12484));
    CHECK_EQ(Mage::IceShardsChill(12487), uint32(12485));
    CHECK_EQ(Mage::IceShardsChill(12488), uint32(0));
    CHECK_EQ(Mage::IceShardsChill(42208), uint32(0));
    CHECK_EQ(Mage::IceShardsChill(0), uint32(0));
}

TEST(MageScripts_BlizzardChillsNothingForAHealOrWithoutTheTalent)
{
    // The script stands for Blizzard's damage (42208) at the after-hit hook, in the game's table too.
    SpellHandlerRegistry registry;
    RegisterMageScripts(registry);
    CheckRowsInTheGame<AfterHitHook>(registry, BLIZZARD_HIT_IDS);
    CHECK(registry.Find<AfterHitHook>(42208) != registry.Find<AfterHitHook>(120));
    SpellRowStorage row;
    BareCreature mage;
    BareCreature target;

    // A heal, and a hit of a mage with no rank of the talent: nothing is cast, and the target holds nothing.
    AfterHitContext heal(mage, target, SpellRow(row, 42208), 900, false, 0, 0, true);
    CHECK(registry.Dispatch<AfterHitHook>(42208, heal).IsContinue());
    AfterHitContext untalented(mage, target, SpellRow(row, 42208), 900, false, 0, 0, false);
    CHECK(registry.Dispatch<AfterHitHook>(42208, untalented).IsContinue());
    CHECK(target.Auras().GetSpellAuraHolderMap().empty());

    // Rank 2 held without its aura of effect 0 and its chill not in the spell store: nothing is cast.
    CHECK(sSpellStore.LookupEntry(12485) == NULL);
    HolderStorage talentStorage;
    mage.HoldAura(12487, EmptyHolder(talentStorage));
    AfterHitContext talented(mage, target, SpellRow(row, 42208), 900, false, 0, 0, false);
    CHECK(registry.Dispatch<AfterHitHook>(42208, talented).IsContinue());
    CHECK(target.Auras().GetSpellAuraHolderMap().empty());
}
