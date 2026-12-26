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

/**
 * @file PowerAmount.cpp
 * @brief The signed powers. PowerAmountReached, the casts of aura 328, is spells/auras/PowerAmountReached.cpp.
 */

#include "PowerAmount.h"
#include "Unit.h"

int32 LeastPower(Unit const& unit, Powers power)
{
    return power == POWER_ECLIPSE ? -int32(unit.GetMaxPower(power)) : 0;
}

int32 SignedPower(Unit const& unit, Powers power)
{
    return int32(unit.GetPower(power));
}

bool ReachesPowerAmount(int32 before, int32 now, int32 amount)
{
    if (amount > 0)
    {
        return before < amount && now >= amount;
    }
    return amount < 0 && before > amount && now <= amount;
}

void EmptyPower(Unit& unit, Powers power)
{
    int32 const before = SignedPower(unit, power);
    unit.SetPower(power, 0);
    if (!before)
    {
        PowerAmountReached(unit, power, 0, 0);
    }
}
