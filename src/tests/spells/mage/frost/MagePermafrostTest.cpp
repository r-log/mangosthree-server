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

/// Tests of the mage's Permafrost, the script of spells/classes/mage/frost/Permafrost.cpp:
/// its leaves and its rows at the hooks it registers them on, as the client's data holds the spells
/// they name.

#include "TestHarness.h"
#include "spells/classes/mage/Mage.h"
#include "spells/classes/mage/frost/Permafrost.h"
#include "spells/mage/MageTestHelpers.h"
#include "spells/data/SpellTables.h"

using namespace MageTests;

TEST(MageScripts_PermafrostHealsTheRanksPercentOfTheHitTruncated)
{
    CHECK_EQ(Mage::PermafrostHeal(800, 15), int32(120));
    CHECK_EQ(Mage::PermafrostHeal(800, 10), int32(80));
    CHECK_EQ(Mage::PermafrostHeal(800, 5), int32(40));
    CHECK_EQ(Mage::PermafrostHeal(801, 15), int32(120));
    CHECK_EQ(Mage::PermafrostHeal(806, 15), int32(120));
    CHECK_EQ(Mage::PermafrostHeal(807, 15), int32(121));
    CHECK_EQ(Mage::PermafrostHeal(800, 0), int32(0));
    CHECK_EQ(Mage::PermafrostHeal(800, -5), int32(0));
    CHECK_EQ(Mage::PermafrostHeal(0, 15), int32(0));
    CHECK_EQ(Mage::PermafrostHeal(4000000000u, 15), int32(600000000));
}

TEST(MageScripts_PermafrostsProcHealsNothingWithoutAPetAndLeavesItsModifiersAlone)
{
    // The three ranks share one body at the proc hook. Effect 1 of rank 3, a flat modifier, is its handler's; the dummy
    // effect of a mage with no pet fails with nothing cast.
    AddProcEffectRows();
    SpellHandlerRegistry registry;
    RegisterMageScripts(registry);
    CHECK(OneProcBody(registry, PERMAFROST_IDS) != NULL);
    BareCreature owner;
    BareCreature victim;
    HolderStorage storage;
    SpellAuraHolder& holder = EmptyHolder(storage);
    CHECK(Proc(registry, owner, 12571, EFFECT_INDEX_1, holder, NULL, PROC_EX_NORMAL_HIT, -10, &victim, 800)
              .IsContinue());
    SpellHandlerOutcome<SpellAuraProcResult> noPet =
        Proc(registry, owner, 12571, EFFECT_INDEX_0, holder, NULL, PROC_EX_NORMAL_HIT, 15, &victim, 800);
    CHECK(noPet.IsReturn());
    CHECK_EQ(int(noPet.GetValue()), int(SPELL_AURA_PROC_FAILED));
    CHECK(owner.GetPet() == NULL);
}
