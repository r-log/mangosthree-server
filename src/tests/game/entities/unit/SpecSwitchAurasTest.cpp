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

/// The auras a specialization switch takes (entities/unit/SpecSwitchAuras.h), on the retail 4.3.4 switch of a
/// priest: his own class buffs and forms go; an item's aura, another family's, another caster's, a passive, a stance, a
/// harmful aura and Preparation stay.

#include "support/TestHarness.h"

#include "entities/unit/SpecSwitchAuras.h"

namespace
{
    uint32 const kWarriorFamily = 4;
    uint32 const kPriestFamily = 6;

    /// His own helpful priest buff: Inner Fire.
    SpecSwitchAura OwnBuff()
    {
        return { 588, kPriestFamily, true, false, false, false, true };
    }
}

TEST(SpecSwitchAuras_HisOwnClassBuffAndFormGo)
{
    CHECK(LeavesAtSpecSwitch(OwnBuff(), kPriestFamily));
    SpecSwitchAura form = OwnBuff();
    form.spellId = 15473;    // Shadowform: a form he can cancel
    CHECK(LeavesAtSpecSwitch(form, kPriestFamily));
}

TEST(SpecSwitchAuras_AStanceAndPreparationStay)
{
    SpecSwitchAura stance = { 2457, kWarriorFamily, true, false, false, true, true };
    CHECK(!LeavesAtSpecSwitch(stance, kWarriorFamily));
    SpecSwitchAura const preparation = { 44521, kWarriorFamily, true, false, false, false, true };
    CHECK(!LeavesAtSpecSwitch(preparation, kWarriorFamily));
    stance.stance = false;
    CHECK(LeavesAtSpecSwitch(stance, kWarriorFamily));
}

TEST(SpecSwitchAuras_TheOthersStay)
{
    SpecSwitchAura aura = OwnBuff();
    aura.spellFamily = 0;
    CHECK(!LeavesAtSpecSwitch(aura, kPriestFamily));
    aura = OwnBuff();
    aura.ownCast = false;
    CHECK(!LeavesAtSpecSwitch(aura, kPriestFamily));
    aura = OwnBuff();
    aura.itemCast = true;
    CHECK(!LeavesAtSpecSwitch(aura, kPriestFamily));
    aura = OwnBuff();
    aura.passive = true;
    CHECK(!LeavesAtSpecSwitch(aura, kPriestFamily));
    aura = OwnBuff();
    aura.positive = false;
    CHECK(!LeavesAtSpecSwitch(aura, kPriestFamily));
    CHECK(!LeavesAtSpecSwitch(OwnBuff(), 0));
}
