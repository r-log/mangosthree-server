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

#include "combat/Energy.h"

TEST(PetFocus_TheFlatFieldIsThePercentOfFive)
{
    static float const products[] = { 1.0f, 1.1f, 1.2f, 1.3f };
    static float const flats[] = { 0.0f, 0.5f, 1.0f, 1.5f };
    for (std::size_t i = 0; i < 4; ++i)
    {
        float const off = Combat::FocusRegenModifier(1.0f, products[i]) - flats[i];
        CHECK(off < 0.001f && off > -0.001f);
    }
}

TEST(PetFocus_EightSecondsOfStepsGiveTheWholeRate)
{
    for (float perSecond : { 5.0f, 6.0f, 6.5f })
    {
        float carry = 0.0f;
        uint32 total = 0;
        for (uint32 ms = 0; ms < 8000; ms += Combat::PET_FOCUS_STEP_MS)
        {
            total += Combat::EnergyGained(perSecond, Combat::PET_FOCUS_STEP_MS, carry);
        }
        CHECK_EQ(total, uint32(perSecond * 8.0f));
    }
}
