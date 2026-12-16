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

#include "combat/MagicResistance.h"

#include <algorithm>
#include <cmath>

float Combat::ResistanceLevelConstant(uint32 casterLevel)
{
    if (casterLevel < 20)
    {
        casterLevel = 20;
    }
    float const level = float(casterLevel);
    if (casterLevel <= 60)
    {
        return 2.5f * level;
    }
    return level * level - 127.5f * level + 4200.0f;
}

float Combat::AverageResistance(int32 resistance, uint32 casterLevel)
{
    if (resistance <= 0)
    {
        return 0.0f;
    }
    float const r = float(resistance);
    float const average = r / (r + ResistanceLevelConstant(casterLevel));
    return std::min(average, kMaxAverageResistance);
}

int32 Combat::BinaryResistChance(int32 resistance, uint32 casterLevel)
{
    if (resistance <= 0)
    {
        return 0;
    }
    double const r = double(resistance);
    double const k = double(ResistanceLevelConstant(casterLevel)) * kBinaryResistLevelFactor;
    return int32(10000.0 * r / (r + k));
}

uint32 Combat::PartialResistTenths(float averageResistance, uint32 roll)
{
    double const average = double(averageResistance);
    if (average < 0.10)
    {
        // the era's formula has no steps below 0%, so the mean is kept with a single 10% step
        return double(roll) < average * 100000.0 ? 1u : 0u;
    }
    double const position = double(roll) / 10000.0;
    double cumulative = 0.0;
    uint32 last = 0;
    for (uint32 step = 0; step <= 10; ++step)
    {
        double const share = 0.5 - 2.5 * std::fabs(double(step) / 10.0 - average);
        if (share <= 0.0)
        {
            continue;
        }
        cumulative += share;
        last = step;
        if (position < cumulative)
        {
            return step;
        }
    }
    return last;
}

int32 Combat::EffectiveResistance(int32 base, int32 targetResistanceMod, int32 penetration)
{
    return std::max(0, base + targetResistanceMod - penetration);
}

bool Combat::IsDamageOnlyEffect(uint32 effect, uint32 aura)
{
    switch (effect)
    {
        case 0:     // no effect
        case 2:     // SCHOOL_DAMAGE
        case 9:     // HEALTH_LEECH
            return true;
        case 6:     // APPLY_AURA
        case 35:    // APPLY_AREA_AURA_PARTY
        case 65:    // APPLY_AREA_AURA_RAID
        case 119:   // APPLY_AREA_AURA_PET
        case 128:   // APPLY_AREA_AURA_FRIEND
        case 129:   // APPLY_AREA_AURA_ENEMY
            return aura == 3 || aura == 53 || aura == 89;   // PERIODIC_DAMAGE, PERIODIC_LEECH, PERIODIC_DAMAGE_PERCENT
        default:
            return false;
    }
}
