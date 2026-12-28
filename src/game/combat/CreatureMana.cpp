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

#include "combat/CreatureMana.h"

#include "data/dbc/DBCStores.h"
#include "entities/creature/Creature.h"

#include <algorithm>
#include <cmath>
#include <iterator>

namespace
{
/// X of a class at a level, measured: (retail rate - 0.001) / the client's ratio.
struct ManaPoint
{
    uint32 level;
    float x;
};

// UNIT_FIELD_POWER_REGEN_FLAT_MODIFIER of creatures in the retail 4.3.4 captures (build 15595). The levels between,
// below and above these are estimates.
ManaPoint const PALADIN_POINTS[] = { { 7, 122.42f }, { 8, 122.42f }, { 9, 129.94f }, { 15, 178.10f }, { 85, 2836.84f } };
ManaPoint const MAGE_POINTS[] = { { 8, 172.28f }, { 9, 189.26f }, { 10, 197.94f }, { 17, 436.97f }, { 85, 7810.32f } };

uint32 const LAST_MEASURED_LEVEL = 85;

/// The point `level` of the line through `from` and `to` in the logarithm of X.
float Geometric(ManaPoint const& from, ManaPoint const& to, uint32 level)
{
    float const share = (float(level) - float(from.level)) / (float(to.level) - float(from.level));
    return from.x * std::pow(to.x / from.x, share);
}

/**
 * @brief X of a level: geometric between two measured levels; below the first, on the line from it to the first point
 * that differs, never under 1; above 85, that of 85.
 */
template <size_t N>
float ManaX(ManaPoint const (&points)[N], uint32 level)
{
    level = std::min(level, LAST_MEASURED_LEVEL);
    ManaPoint const& first = points[0];
    if (level < first.level)
    {
        ManaPoint const* other = std::find_if(std::begin(points), std::end(points),
                                              [&first](ManaPoint const& point) { return point.x != first.x; });
        return std::max(1.0f, Geometric(first, *other, level));
    }
    size_t next = 1;
    while (next + 1 < N && points[next].level < level)
    {
        ++next;
    }
    return Geometric(points[next - 1], points[next], level);
}
}

float Combat::CreatureManaPerSecond(uint32 unitClass, uint32 level, float ratio)
{
    switch (unitClass)
    {
        case CLASS_PALADIN:
            return 0.001f + ManaX(PALADIN_POINTS, level) * ratio;
        case CLASS_MAGE:
            return 0.001f + ManaX(MAGE_POINTS, level) * ratio;
        default:
            return 0.0f;
    }
}

float Combat::CreatureCombatManaRegen(Creature const& creature)
{
    if (creature.IsPet() || creature.GetCharmerOrOwnerGuid() || creature.GetPowerType() != POWER_MANA)
    {
        return 0.0f;
    }
    uint32 const unitClass = creature.getClass();
    uint32 const level = std::max(1u, std::min(creature.getLevel(), LAST_MEASURED_LEVEL));
    GtRegenMPPerSptEntry const* ratio = sGtRegenMPPerSptStore.LookupEntry((unitClass - 1) * GT_MAX_LEVEL + level - 1);
    return ratio ? CreatureManaPerSecond(unitClass, level, ratio->ratio) : 0.0f;
}

void Combat::WriteCreatureManaRegen(Creature& creature)
{
    float const perSecond = CreatureCombatManaRegen(creature);
    if (perSecond > 0.0f)
    {
        creature.SetFloatValue(UNIT_FIELD_POWER_REGEN_FLAT_MODIFIER, perSecond);
    }
}

float Combat::CarryWholePoints(float amount, float& carry)
{
    if (amount <= 0.0f)
    {
        return amount;
    }
    float const total = amount + carry;
    float const whole = std::floor(total);
    carry = total - whole;
    return whole;
}
