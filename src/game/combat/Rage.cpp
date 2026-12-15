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

#include "combat/Rage.h"

#include "Unit.h"
#include "data/GameConfig.h"

#include <algorithm>
#include <cmath>

namespace
{
    /// The rage a hit pays for a hit of all of the victim's maximum health, in tenths: 0.4 rage for each 1% of it, 40
    /// rage for the whole (the retail 4.3.4 capture of 2012-05-28: 0.38 for five warriors, the range 0.33 to 0.45).
    constexpr double RAGE_TAKEN_TENTHS_PER_FULL_HEALTH = 400.0;

    /// The least a hit pays, in tenths: 1 rage a hit.
    constexpr uint32 RAGE_TAKEN_FLOOR_TENTHS = 10;

    /// What Berserker Rage (18499) multiplies a hit's rage by (the text's "extra Rage generation when taking damage";
    /// the retail 4.3.4 capture measured 1.29).
    constexpr double RAGE_TAKEN_BERSERKER_FACTOR = 1.3;

    /// Far more tenths than a rage bar holds (1000) and few enough for a 32-bit word: a hit of many times the
    /// victim's health, and a large rate, are held here before the amount is rounded to a whole number.
    constexpr double RAGE_TAKEN_TENTHS_CAP = 1.0e9;
}

uint32 Combat::WhiteSwingRage(uint32 baseAttackTimeMs, bool offHand, int32 rageFromDamageDealtPct, float rate)
{
    int64 const percent = int64(100) + rageFromDamageDealtPct;
    if (percent <= 0 || rate <= 0.0f)
    {
        return 0;
    }
    uint64 rage = uint64(65) * baseAttackTimeMs * uint64(percent) / 100000;
    if (offHand)
    {
        rage /= 2;
    }
    return uint32(std::floor(double(rage) * double(rate)));
}

bool Combat::SwingPaysRage(uint32 hitOutcome, uint32 victimState)
{
    if (hitOutcome == MELEE_HIT_MISS || victimState == VICTIMSTATE_EVADES)
    {
        return false;
    }
    if (hitOutcome == MELEE_HIT_EVADE)
    {
        return victimState == VICTIMSTATE_IS_IMMUNE;
    }
    return true;
}

uint32 Combat::SwingRage(CalcDamageInfo const& swing)
{
    Unit const* attacker = swing.attacker;
    if (!attacker || attacker->GetTypeId() != TYPEID_PLAYER || attacker->GetPowerType() != POWER_RAGE)
    {
        return 0;
    }
    if (swing.attackType != BASE_ATTACK && swing.attackType != OFF_ATTACK)
    {
        return 0;
    }
    if (!SwingPaysRage(uint32(swing.hitOutCome), swing.TargetState))
    {
        return 0;
    }
    return WhiteSwingRage(SwingBaseTimeMs(*attacker, swing.attackType), swing.attackType == OFF_ATTACK,
                          attacker->GetTotalAuraModifier(SPELL_AURA_MOD_RAGE_FROM_DAMAGE_DEALT),
                          sGameConfig.getConfig(CONFIG_FLOAT_RATE_POWER_RAGE_INCOME));
}

uint32 Combat::SwingBaseTimeMs(Unit const& attacker, WeaponAttackType hand)
{
    // the base time to the millisecond: the float quotient of GetAttackTime can fall one short under haste
    return uint32(std::lround(attacker.GetFloatValue(UNIT_FIELD_BASEATTACKTIME + hand) /
                              attacker.m_modAttackSpeedPct[hand]));
}

uint32 Combat::RageFromDamageTaken(uint32 damage, uint32 maxHealth, bool berserker, float rate)
{
    if (!damage || !maxHealth || rate <= 0.0f)
    {
        return 0;
    }
    double const share = RAGE_TAKEN_TENTHS_PER_FULL_HEALTH * double(damage) *
                         (berserker ? RAGE_TAKEN_BERSERKER_FACTOR : 1.0) / double(maxHealth);
    uint32 const tenths =
        std::max(RAGE_TAKEN_FLOOR_TENTHS, uint32(std::lround(std::min(share, RAGE_TAKEN_TENTHS_CAP))));
    return uint32(std::floor(std::min(double(tenths) * double(rate), RAGE_TAKEN_TENTHS_CAP)));
}
