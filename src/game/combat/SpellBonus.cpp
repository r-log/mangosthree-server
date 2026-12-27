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

#include "combat/SpellBonus.h"

#include "data/dbc/SharedDefines.h"

#include <algorithm>
#include <cmath>
#include <limits>

namespace Combat
{
    uint32 SpellCriticalHealingBonus(uint32 damage, float criticalHealingMultiplier)
    {
        // Calculate critical bonus
        int32 crit_bonus = damage;

        if (crit_bonus > 0)
        {
            damage += crit_bonus;
        }

        damage = int32(damage * criticalHealingMultiplier);

        return damage;
    }

    uint32 CriticalBaseClass(uint32 dmgClass, bool periodic)
    {
        return periodic && dmgClass == SPELL_DAMAGE_CLASS_RANGED ? uint32(SPELL_DAMAGE_CLASS_MAGIC) : dmgClass;
    }

    int32 SpellCritDamageBonusBase(uint32 damage, uint32 dmgClass, int32 critDamageBonusPct)
    {
        // Calculate critical bonus
        int32 crit_bonus;
        switch (dmgClass)
        {
            case SPELL_DAMAGE_CLASS_MELEE:                      // for melee based spells is 100%
            case SPELL_DAMAGE_CLASS_RANGED:
                crit_bonus = damage;
                break;
            default:
                crit_bonus = damage / 2;                        // for spells is 50%
                break;
        }

        // Apply SPELL_AURA_MOD_CRIT_DAMAGE_BONUS modifier first
        crit_bonus += int32((damage + crit_bonus) * float(critDamageBonusPct / 100.0f));

        return crit_bonus;
    }

    uint32 SpellCritDamageBonusTaken(uint32 damage, int32 crit_bonus, bool hasVictim,
                                     uint32 dmgClass, bool isRangedAttack,
                                     int32 victimRangedCritDamageMod,
                                     int32 victimMeleeCritDamageMod,
                                     int32 victimSpellCritDamageMod)
    {
        if (!hasVictim)
        {
            return damage += crit_bonus;
        }

        int32 critPctDamageMod = 0;
        if (dmgClass >= SPELL_DAMAGE_CLASS_MELEE)
        {
            if (isRangedAttack)
            {
                critPctDamageMod += victimRangedCritDamageMod;
            }
            else
            {
                critPctDamageMod += victimMeleeCritDamageMod;
            }
        }
        else
        {
            critPctDamageMod += victimSpellCritDamageMod;
        }

        if (critPctDamageMod != 0)
        {
            crit_bonus = int32(crit_bonus * float((100.0f + critPctDamageMod) / 100.0f));
        }

        if (crit_bonus > 0)
        {
            damage += crit_bonus;
        }

        return damage;
    }

    float SpellDamageTakenPercent(float TakenTotalMod, float mechanicDamageTakenMultiplier,
                                  bool isAreaOfEffectSpell, float aoeDamageAvoidanceMultiplier,
                                  bool isPet, float petAoeDamageAvoidanceMultiplier)
    {
        // Mod damage from spell mechanic
        TakenTotalMod *= mechanicDamageTakenMultiplier;

        // Mod damage taken from AoE spells
        if (isAreaOfEffectSpell)
        {
            TakenTotalMod *= aoeDamageAvoidanceMultiplier;
            if (isPet)
            {
                TakenTotalMod *= petAoeDamageAvoidanceMultiplier;
            }
        }

        return TakenTotalMod;
    }

    float SpellHealingTakenPercent(int32 healingPctNegative, int32 healingPctPositive)
    {
        float  TakenTotalMod = 1.0f;

        // Healing taken percent
        float minval = float(healingPctNegative);
        if (minval)
        {
            TakenTotalMod *= (100.0f + minval) / 100.0f;
        }

        float maxval = float(healingPctPositive);
        // no SPELL_AURA_MOD_PERIODIC_HEAL positive cases
        if (maxval)
        {
            TakenTotalMod *= (100.0f + maxval) / 100.0f;
        }

        return TakenTotalMod;
    }

    SpellLegacyValue SpellLegacyValueRange(uint32 level, uint32 maxLevel, uint32 baseLevel,
                                           float pointsPerLevel, int32 basePoints, int32 dieSides,
                                           float pointsPerResource)
    {
        if (maxLevel)
        {
            level = std::min(level, maxLevel);
        }
        if (baseLevel)
        {
            level = level > baseLevel ? level - baseLevel : 0;
        }

        // a spell with no level part, or a caster with no level bonus, keeps its base points exactly: a float holds 24 bits
        int32 base = basePoints;
        if (pointsPerLevel != 0.0f && level != 0)
        {
            float const levelPart = pointsPerLevel * float(level);
            float x = float(basePoints) + levelPart;
            // the client snaps the sum to 1/128 before the final round (Spell_C.cpp:4425-4431); from 2^16 a float holds no
            // finer step than 1/128 and from 2^23 no fraction at all, where adding 0.5 would round a tie to even instead
            if (std::fabs(x) < 65536.0f)
            {
                x = std::floor(x * 128.0f + 0.5f) / 128.0f;
            }
            if (std::fabs(x) < 8388608.0f)
            {
                x = std::floor(x + 0.5f);
            }
            // 2147483648.0f is 2^31: the first float above the int32 range
            if (x >= 2147483648.0f)
            {
                base = std::numeric_limits<int32>::max();
            }
            else if (x <= -2147483648.0f)
            {
                base = std::numeric_limits<int32>::min();
            }
            else
            {
                base = int32(x);
            }
        }

        SpellLegacyValue result;
        result.level = level;
        if (dieSides == 0)
        {
            result.minPoints = base;
            result.maxPoints = base;
        }
        else
        {
            int64 const low = int64(base) + std::min(int32(1), dieSides);
            int64 const high = int64(base) + std::max(int32(1), dieSides);
            result.minPoints = int32(std::max<int64>(std::numeric_limits<int32>::min(), std::min<int64>(std::numeric_limits<int32>::max(), low)));
            result.maxPoints = int32(std::max<int64>(std::numeric_limits<int32>::min(), std::min<int64>(std::numeric_limits<int32>::max(), high)));
        }
        result.comboDamage = pointsPerResource;
        return result;
    }

    int32 AttackPowerBonus(float coefficient, float attackPower)
    {
        return int32(coefficient * attackPower);
    }

    bool PeriodicDamageTakesDoneStep(uint32 amount, bool coefficientCaster)
    {
        return amount != 0 || coefficientCaster;
    }

    bool PeriodicDamageEndsAtZero(uint32 amount, float terms)
    {
        return amount == 0 && terms == 0.0f;
    }

    bool DonePercentFitsSchool(int32 miscValue, uint32 spellSchoolMask, uint32 weaponSchoolMask, bool periodic)
    {
        uint32 const misc = uint32(miscValue);
        if (!(misc & spellSchoolMask))
        {
            return false;
        }

        if (periodic && !(spellSchoolMask & uint32(SPELL_SCHOOL_MASK_NORMAL)))
        {
            return true;
        }

        return (misc & weaponSchoolMask) != 0;
    }

    int32 SpellPowerBenefit(uint32 schoolMask, int32 schoolSpellPower, int32 physicalDamageDone)
    {
        if (!(schoolMask & uint32(SPELL_SCHOOL_MASK_NORMAL)))
        {
            return schoolSpellPower;
        }

        if (schoolMask == uint32(SPELL_SCHOOL_MASK_NORMAL))
        {
            return physicalDamageDone;
        }

        return std::max(schoolSpellPower, physicalDamageDone);
    }

    int32 ScaledAuraPoints(float scaledBase)
    {
        float const rounded = std::round(scaledBase);           // half away from zero
        if (std::isnan(rounded))
        {
            return 0;
        }
        if (rounded >= 2147483648.0f)
        {
            return std::numeric_limits<int32>::max();
        }
        if (rounded <= -2147483648.0f)
        {
            return std::numeric_limits<int32>::min();
        }
        return int32(rounded);
    }

    float MasteryAmount(float coefficient, float masteryPoints)
    {
        return coefficient * masteryPoints;
    }

    bool MasteryCounts(std::vector<uint32> const& masteryAuraSpells, std::vector<uint32> const& treeSpells)
    {
        for (uint32 spell : masteryAuraSpells)
        {
            if (std::find(treeSpells.begin(), treeSpells.end(), spell) == treeSpells.end())
            {
                return true;
            }
        }
        return false;
    }

    int32 DotShareTick(float amount, uint32 percent, uint32 ticks)
    {
        if (!ticks)
        {
            return 0;
        }
        return int32(amount * percent / 100) / int32(ticks);
    }

    int32 HitShareTick(uint32 dealt, float taken, uint32 percent, uint32 ticks)
    {
        float const base = taken > 0.0f ? float(uint32(float(dealt) / taken + 0.5f)) : float(dealt);
        return DotShareTick(base, percent, ticks);
    }

    int32 HasteScaledCooldown(int32 cooldownMs, float multiplier, int32 percent)
    {
        if (cooldownMs <= 0 || percent <= 0 || !(multiplier > 0.0f) || multiplier >= 1.0f)
        {
            return cooldownMs;
        }
        double const scale = 1.0 + (double(multiplier) - 1.0) * double(percent) / 100.0;
        double const scaled = double(cooldownMs) * scale;
        return scaled <= 0.0 ? 0 : int32(std::nearbyint(scaled));
    }
}
