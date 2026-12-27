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

#include "combat/Energy.h"
#include "data/dbc/SharedDefines.h"
#include "entities/object/UpdateFields.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"

#include <algorithm>

uint32 Combat::EnergyGained(float perSecond, uint32 ms, float& carry)
{
    float const due = std::max(carry + perSecond * float(ms) / 1000.0f, 0.0f);
    // the thousandth keeps a sum of split payments from ending a float's error short of a whole point
    uint32 const whole = uint32(due + 0.001f);
    carry = std::max(due - float(whole), 0.0f);
    return whole;
}

float Combat::FocusRegenModifier(float rate, float product)
{
    return FOCUS_PER_SECOND * rate * product - FOCUS_PER_SECOND;
}

float Combat::FocusRegenModifier(Unit const& unit, float rate)
{
    return FocusRegenModifier(rate, unit.Auras().GetTotalAuraMultiplierByMiscValue(SPELL_AURA_MOD_POWER_REGEN_PERCENT,
                                                                                   POWER_FOCUS));
}

float Combat::EnergyRegenModifier(float rate, int32 percent)
{
    float const perSecond = ENERGY_PER_SECOND * rate * (1.0f + float(percent) / 100.0f);
    return std::max(perSecond, 0.0f) - ENERGY_PER_SECOND;
}

float Combat::EnergyRegenModifier(Unit const& unit, float rate)
{
    UnitAuras const& auras = unit.Auras();
    // one aura that takes all of it stops energy, whatever the others add
    if (auras.GetMaxNegativeAuraModifierByMiscValue(SPELL_AURA_MOD_POWER_REGEN_PERCENT, POWER_ENERGY) <= -100)
    {
        return -ENERGY_PER_SECOND;
    }
    return EnergyRegenModifier(rate, auras.GetTotalAuraModifierByMiscValue(SPELL_AURA_MOD_POWER_REGEN_PERCENT,
                                                                           POWER_ENERGY));
}

bool Combat::WriteRegenModifier(Unit& unit, Powers power, float modifier)
{
    uint32 const index = unit.GetPowerIndex(power);
    if (index == INVALID_POWER_INDEX)
    {
        return false;
    }
    bool wrote = false;
    for (uint16 field : { uint16(UNIT_FIELD_POWER_REGEN_FLAT_MODIFIER),
                          uint16(UNIT_FIELD_POWER_REGEN_INTERRUPTED_FLAT_MODIFIER) })
    {
        if (unit.GetFloatValue(field + index) != modifier)
        {
            unit.SetFloatValue(field + index, modifier);
            wrote = true;
        }
    }
    return wrote;
}

bool Combat::WriteFocusRegen(Unit& unit, float modifier)
{
    return WriteRegenModifier(unit, POWER_FOCUS, modifier);
}

bool Combat::RegenTimerRanOut(uint32& timer, uint32 diff, uint32& late)
{
    late = 0;
    if (!timer)
    {
        return false;
    }
    if (diff < timer)
    {
        timer -= diff;
        return false;
    }
    late = diff - timer;
    timer = 0;
    return true;
}

bool Combat::EnergyAbilityFailed(SpellMissInfo miss)
{
    return miss == SPELL_MISS_MISS || miss == SPELL_MISS_DODGE || miss == SPELL_MISS_PARRY ||
           miss == SPELL_MISS_IMMUNE || miss == SPELL_MISS_IMMUNE2;
}

uint32 Combat::EnergySpentOnAvoidedCost(uint32 cost)
{
    return cost - cost * 4 / 5;
}
