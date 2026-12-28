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

/// The auras a specialization switch takes (entities/player/talents/SpecSwitchAuras.h), on the retail 4.3.4 switch of a
/// priest: his own class buffs go; an item's aura, another family's, another caster's, a passive, a shape and a harmful
/// aura stay.

#include "support/TestHarness.h"

#include "entities/player/talents/SpecSwitchAuras.h"

namespace
{
    uint32 const kPriestFamily = 6;

    /// His own helpful priest buff: Inner Fire.
    SpecSwitchAura OwnBuff()
    {
        return { kPriestFamily, true, false, false, false, true };
    }
}

TEST(SpecSwitchAuras_HisOwnClassBuffGoes)
{
    CHECK(LeavesAtSpecSwitch(OwnBuff(), kPriestFamily));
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
    aura.shapeshift = true;
    CHECK(!LeavesAtSpecSwitch(aura, kPriestFamily));
    aura = OwnBuff();
    aura.positive = false;
    CHECK(!LeavesAtSpecSwitch(aura, kPriestFamily));
    CHECK(!LeavesAtSpecSwitch(OwnBuff(), 0));
}
