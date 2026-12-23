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

/// Tests of the mage's Cone Of Cold, the script of spells/classes/mage/frost/ConeOfCold.cpp:
/// its leaves and its rows at the hooks it registers them on, as the client's data holds the spells
/// they name.

#include "support/TestHarness.h"
#include "spells/classes/mage/Mage.h"
#include "spells/classes/mage/frost/ConeOfCold.h"
#include "game/spells/classes/mage/MageTestHelpers.h"
#include "spells/hooks/AfterHitHook.h"

using namespace MageTests;

TEST(MageScripts_ImprovedConeOfColdsFreezeIsTheRanksOwn)
{
    CHECK_EQ(Mage::ImprovedConeOfColdFreeze(11190), uint32(83301));
    CHECK_EQ(Mage::ImprovedConeOfColdFreeze(12489), uint32(83302));
    CHECK_EQ(Mage::ImprovedConeOfColdFreeze(120), uint32(0));
    CHECK_EQ(Mage::ImprovedConeOfColdFreeze(83301), uint32(0));
    CHECK_EQ(Mage::ImprovedConeOfColdFreeze(0), uint32(0));
}

TEST(MageScripts_ConeOfColdFreezesNothingForAHealOrWithoutTheTalent)
{
    SpellHandlerRegistry registry;
    RegisterMageScripts(registry);
    SpellRowStorage row;
    BareCreature mage;
    BareCreature target;

    // A heal, and a hit of a mage with no rank of the talent: nothing is cast, and the target holds nothing.
    AfterHitContext heal(mage, target, SpellRow(row, 120), 900, false, 0, 0, true);
    CHECK(registry.Dispatch<AfterHitHook>(120, heal).IsContinue());
    AfterHitContext untalented(mage, target, SpellRow(row, 120), 900, false, 0, 0, false);
    CHECK(registry.Dispatch<AfterHitHook>(120, untalented).IsContinue());
    CHECK(target.Auras().GetSpellAuraHolderMap().empty());

    // Rank 2 with its freeze not in the spell store: nothing is cast.
    CHECK(sSpellStore.LookupEntry(83302) == NULL);
    HolderStorage talentStorage;
    mage.HoldAura(12489, EmptyHolder(talentStorage));
    AfterHitContext talented(mage, target, SpellRow(row, 120), 900, true, 0, 0, false);
    CHECK(registry.Dispatch<AfterHitHook>(120, talented).IsContinue());
    CHECK(target.Auras().GetSpellAuraHolderMap().empty());
}
