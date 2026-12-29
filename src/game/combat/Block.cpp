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

#include "combat/Block.h"

#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "entities/unit/UnitCombat.h"
#include "spells/SpellScriptQueries.h"
#include "spells/data/SpellAuraDefines.h"
#include "spells/data/tables/DamageTables.h"

#include <algorithm>
#include <cmath>

namespace
{
    /// The most a block can stop, in points: what a 32-bit amount holds.
    constexpr double BLOCKED_AMOUNT_CAP = 4294967295.0;

    /// Whether `victim` holds a spell whose critical block chance takes the excess of its avoidance as well
    /// (Spells::ExcessToCriticalBlock: Shield Block).
    bool HoldsExcessToCriticalBlock(Unit const& victim)
    {
        for (uint32 index = 0; uint32 const spellId = Spells::ExcessToCriticalBlockSpellAt(index); ++index)
        {
            if (victim.Auras().HasAura(spellId))
            {
                return true;
            }
        }
        return false;
    }
}

uint32 Combat::BlockedAmount(uint32 damage, float pct)
{
    if (!damage || pct <= 0.0f)
    {
        return 0;
    }
    double const stopped = double(damage) * double(pct) / 100.0 + 0.5;
    return uint32(std::min(stopped, BLOCKED_AMOUNT_CAP));
}

float Combat::ShieldBlockExcess(float miss, float dodge, float parry, float block)
{
    float const sum = miss + dodge + parry + block;
    return sum > 100.0f ? sum - 100.0f : 0.0f;
}

float Combat::CriticalBlockChance(Unit const& victim, Unit const& attacker)
{
    // a mastery's amount holds a fraction the total of whole amounts drops
    float chance = float(victim.Auras().GetTotalAuraModifier(SPELL_AURA_MOD_BLOCK_CRIT_CHANCE)) +
                   Spells::MasteryFractions(victim, SPELL_AURA_MOD_BLOCK_CRIT_CHANCE);
    if (HoldsExcessToCriticalBlock(victim))
    {
        chance += std::floor(ShieldBlockExcess(attacker.Combat().MeleeMissChanceCalc(&victim, BASE_ATTACK),
                                          victim.Combat().GetUnitDodgeChance(), victim.Combat().GetUnitParryChance(),
                                          victim.Combat().GetUnitBlockChance()));
    }
    return chance;
}
