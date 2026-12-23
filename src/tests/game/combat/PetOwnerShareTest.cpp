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

// The pets that take a share of their master's maximum health and mana, and the maximum it gives. The pairs are
// the retail 4.3.4 sniff's (build 15595): the Water Elemental at four owners' health and two owners' mana.

#include "support/TestHarness.h"

#include "combat/PetOwnerShare.h"

TEST(PetOwnerShare_Table)
{
    Combat::PetOwnerShare const* water = Combat::PetOwnerShareOf(510);
    CHECK(water != nullptr);
    if (water)
    {
        CHECK(water->health == 0.531632);
        CHECK(water->mana == 0.5);
    }
    CHECK(Combat::PetOwnerShareOf(417) == nullptr);
    CHECK(Combat::PetOwnerShareOf(416) == nullptr);
}

TEST(PetOwnerShare_Health)
{
    Combat::PetOwnerShare const* water = Combat::PetOwnerShareOf(510);
    CHECK(water != nullptr);
    if (!water)
    {
        return;
    }
    CHECK_EQ(Combat::PetMaxFromOwner(3946, 137065, water->health), 76814u);
    CHECK_EQ(Combat::PetMaxFromOwner(3946, 150673, water->health), 84048u);
    CHECK_EQ(Combat::PetMaxFromOwner(3946, 101267, water->health), 57782u);
    CHECK_EQ(Combat::PetMaxFromOwner(3946, 113083, water->health), 64064u);
}

TEST(PetOwnerShare_Mana)
{
    Combat::PetOwnerShare const* water = Combat::PetOwnerShareOf(510);
    CHECK(water != nullptr);
    if (!water)
    {
        return;
    }
    CHECK_EQ(Combat::PetMaxFromOwner(6400, 102488, water->mana), 57644u);
    CHECK_EQ(Combat::PetMaxFromOwner(6400, 117154, water->mana), 64977u);
}
