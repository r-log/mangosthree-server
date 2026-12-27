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

#ifndef MANGOSSERVER_COMBAT_SPELLBONUS_H
#define MANGOSSERVER_COMBAT_SPELLBONUS_H

#include "Platform/Define.h"

#include <vector>

class Unit;
struct SpellEntry;

namespace Combat
{
    /**
     * @brief Applies critical healing bonuses for a spell heal.
     *
     * Unit::SpellCriticalHealingBonus, src/game/Object/UnitSpellBonus.cpp:1060-1073 at
     * ce20c27db, moved verbatim. The member's `spellProto` and `pVictim` parameters are
     * never read by the body, so they have no counterpart here.
     *
     * @param damage The base healing amount. The body doubles it and then truncates the
     *        product to int32, so a caller above INT32_MAX/2 is outside the range where
     *        that conversion is defined -- as it already was on Unit.
     * @param criticalHealingMultiplier GetTotalAuraMultiplier(SPELL_AURA_MOD_CRITICAL_HEALING_AMOUNT).
     * @return The healing after critical bonuses.
     */
    uint32 SpellCriticalHealingBonus(uint32 damage, float criticalHealingMultiplier);

    /**
     * @brief The critical damage bonus a spell's damage class earns, before talents.
     *
     * The block at the head of UnitCombat::SpellCriticalDamageBonus,
     * src/game/Object/UnitSpellBonus.cpp:995-1010 at 82e9c4f65, moved verbatim. The
     * ApplySpellMod that follows it stays in the host, which is why this stops at the
     * percentage modifier.
     *
     * @param damage The base damage. `damage + crit_bonus` is uint32 arithmetic here,
     *        exactly as it was on Unit.
     * @param dmgClass spellProto->GetDmgClass().
     * @param critDamageBonusPct GetTotalAuraModifierByMiscMask(SPELL_AURA_MOD_CRIT_DAMAGE_BONUS,
     *        GetSpellSchoolMask(spellProto)).
     * @return The critical bonus to add to the damage.
     */
    int32 SpellCritDamageBonusBase(uint32 damage, uint32 dmgClass, int32 critDamageBonusPct);

    /**
     * @brief The damage class whose critical base a hit takes: a periodic tick of the ranged class takes the magic
     * class's 50% (captures of build 15595: stings and traps 1.50 to 1.55, Explosive Shot 2.0 with its +100%), any
     * other its own.
     *
     * @param dmgClass spellProto->GetDmgClass().
     * @param periodic Whether the damage is a periodic tick.
     */
    uint32 CriticalBaseClass(uint32 dmgClass, bool periodic);

    /**
     * @brief Applies the victim's critical damage modifiers to a spell's crit bonus.
     *
     * The tail of UnitCombat::SpellCriticalDamageBonus,
     * src/game/Object/UnitSpellBonus.cpp:1018-1050 at 82e9c4f65, moved verbatim. The
     * `if (!pVictim) return damage += crit_bonus;` early return stays here as
     * `if (!hasVictim)`; the host gathers the victim's aggregators under the original
     * guards, so each mod is 0 on the arm the body never reads.
     *
     * @param damage The damage the crit bonus is added to.
     * @param crit_bonus The crit bonus after SpellCritDamageBonusBase and the spellmod.
     * @param hasVictim pVictim != NULL.
     * @param dmgClass spellProto->GetDmgClass().
     * @param isRangedAttack GetWeaponAttackType(spellProto) == RANGED_ATTACK, false off
     *        the melee/ranged arm that asks.
     * @param victimRangedCritDamageMod pVictim->GetTotalAuraModifier(SPELL_AURA_MOD_ATTACKER_RANGED_CRIT_DAMAGE).
     * @param victimMeleeCritDamageMod pVictim->GetTotalAuraModifier(SPELL_AURA_MOD_ATTACKER_MELEE_CRIT_DAMAGE).
     * @param victimSpellCritDamageMod pVictim->GetTotalAuraModifierByMiscMask(SPELL_AURA_MOD_ATTACKER_SPELL_CRIT_DAMAGE, ...).
     * @return The damage after critical bonuses.
     */
    uint32 SpellCritDamageBonusTaken(uint32 damage, int32 crit_bonus, bool hasVictim,
                                     uint32 dmgClass, bool isRangedAttack,
                                     int32 victimRangedCritDamageMod,
                                     int32 victimMeleeCritDamageMod,
                                     int32 victimSpellCritDamageMod);

    /**
     * @brief Folds the mechanic and area-of-effect avoidance into a taken-damage multiplier.
     *
     * The block inside UnitCombat::SpellDamageBonusTaken,
     * src/game/Object/UnitSpellBonus.cpp:633-644 at 82e9c4f65, moved verbatim. The aura
     * loops above it and the SpellBaseDamageBonusTaken/SpellBonusWithCoeffs calls below
     * it stay in the host.
     *
     * @param TakenTotalMod The multiplier the aura loops above have already built.
     * @param mechanicDamageTakenMultiplier GetTotalAuraMultiplierByMiscValueForMask(
     *        SPELL_AURA_MOD_MECHANIC_DAMAGE_TAKEN_PERCENT, GetAllSpellMechanicMask(spellProto)).
     * @param isAreaOfEffectSpell IsAreaOfEffectSpell(spellProto).
     * @param aoeDamageAvoidanceMultiplier GetTotalAuraMultiplierByMiscMask(
     *        SPELL_AURA_MOD_AOE_DAMAGE_AVOIDANCE, schoolMask), 1.0f off that arm.
     * @param isPet GetTypeId() == TYPEID_UNIT && ((Creature*)this)->IsPet().
     * @param petAoeDamageAvoidanceMultiplier GetTotalAuraMultiplierByMiscMask(
     *        SPELL_AURA_MOD_PET_AOE_DAMAGE_AVOIDANCE, schoolMask), 1.0f off that arm.
     * @return The taken-damage multiplier.
     */
    float SpellDamageTakenPercent(float TakenTotalMod, float mechanicDamageTakenMultiplier,
                                  bool isAreaOfEffectSpell, float aoeDamageAvoidanceMultiplier,
                                  bool isPet, float petAoeDamageAvoidanceMultiplier);

    /**
     * @brief The healing-taken multiplier from the two SPELL_AURA_MOD_HEALING_PCT extremes.
     *
     * The block at the head of UnitCombat::SpellHealingBonusTaken,
     * src/game/Object/UnitSpellBonus.cpp:1245-1259 at 82e9c4f65, moved verbatim. The
     * SPELL_DAMAGE_CLASS_NONE early return that follows stays in the host, using the
     * multiplier this returns.
     *
     * @param healingPctNegative GetMaxNegativeAuraModifier(SPELL_AURA_MOD_HEALING_PCT).
     * @param healingPctPositive GetMaxPositiveAuraModifier(SPELL_AURA_MOD_HEALING_PCT).
     * @return The healing-taken multiplier.
     */
    float SpellHealingTakenPercent(int32 healingPctNegative, int32 healingPctPositive);

    /// What the legacy (non-GtSpellScaling) arm of UnitCombat::CalculateSpellDamage assigns.
    struct SpellLegacyValue
    {
        /// The caster's level bonus: the client's Spell_C_GetSpellLevelBonus. The host also feeds it to the
        /// level-damage attribute formula.
        uint32 level;
        /// The lowest value the effect can give, level scaling included.
        int32 minPoints;
        /// The highest value; equal to minPoints for die 0 and die 1.
        int32 maxPoints;
        /// The effect's points per combo point.
        float comboDamage;
    };

    /**
     * @brief The value range of a legacy effect, as the 4.3.4 client reads it.
     *
     * Spell_C_GetMinMaxPoints (Spell_C.cpp:4266-4283, 4425-4447): the base is the effect's base points (a value
     * passed by the caller stands where they stand) plus pointsPerLevel * level bonus, rounded half up once
     * (CMath.cpp:611); die 0 gives that base, any other die gives [base + min(1, die), base + max(1, die)], so a
     * die of 1 is exactly base + 1. The level bonus is the client's Spell_C_GetSpellLevelBonus
     * (Spell_C.cpp:1789-1806): min(level, maxLevel) when maxLevel is set, minus baseLevel when baseLevel is set,
     * floored at 0; the spell's own level plays no part. The host draws the die between the two bounds.
     *
     * @param level The caster's level, or the target's where the scaling arm took it.
     * @param maxLevel spellProto->GetMaxLevel().
     * @param baseLevel spellProto->GetBaseLevel().
     * @param pointsPerLevel spellEffect->EffectRealPointsPerLevel.
     * @param basePoints The passed base points, or spellEffect->EffectBasePoints when none is passed.
     * @param dieSides spellEffect->EffectDieSides.
     * @param pointsPerResource spellEffect->EffectPointsPerResource.
     * @return The level bonus, the value bounds and the combo-point points.
     */
    SpellLegacyValue SpellLegacyValueRange(uint32 level, uint32 maxLevel, uint32 baseLevel,
                                           float pointsPerLevel, int32 basePoints, int32 dieSides,
                                           float pointsPerResource);

    /**
     * @brief The attack-power part of one hit or tick.
     *
     * @param coefficient The attack-power coefficient that applies, after the spell modifiers.
     * @param attackPower The attack power the part is taken of.
     * @return `coefficient` times `attackPower`, truncated to int32 as the done total is.
     */
    int32 AttackPowerBonus(float coefficient, float attackPower);

    /**
     * @brief Whether the done step of a melee- or ranged-class periodic damage aura runs on an amount of 0.
     *
     * UnitCombat::MeleeDamageBonusDone leaves an amount of 0 at 0 before it reads any term. A periodic damage aura
     * whose whole value is its coefficient terms holds 0 as its amount (Censure, 31803: base points 0, 0.014 of the
     * spell power and 0.027 of the attack power a stack), so for the casters whose coefficients are the spell's own, a
     * player and a pet, it takes the step; any other amount takes it, any other caster's 0 stays 0.
     *
     * @param amount The aura's amount before the done step (stacks included).
     * @param coefficientCaster Whether the caster is a player or a pet.
     * @return true when the done step is to run.
     */
    bool PeriodicDamageTakesDoneStep(uint32 amount, bool coefficientCaster);

    /**
     * @brief Whether a periodic damage aura's done step leaves an amount of 0 at 0.
     *
     * A spell with no coefficient term adds nothing to an amount of 0, and no spell modifier adds to it either: the
     * step returns 0 as it did before it ran on a 0 amount.
     *
     * @param amount The aura's amount before the done step.
     * @param terms The coefficient terms of one stack (spell power and attack power shares) the step reckoned.
     * @return true when the result is 0 whatever the percents.
     */
    bool PeriodicDamageEndsAtZero(uint32 amount, float terms);

    /**
     * @brief Whether a damage-done percent aura applies to a melee- or ranged-class spell that is not weapon damage.
     *
     * The aura applies when its school bits meet the spell's school and, for a hit, the weapon's school (the percents
     * already in a weapon's damage are not taken twice). A periodic damage aura of a spell with no physical school
     * takes the percents of its own school alone: the weapon's school plays no part in a damage over time that is not
     * the weapon's (Inquisition's +30% Holy damage done, school bit 2, reaches Censure, school 2, whose caster's
     * weapon school is physical).
     *
     * @param miscValue The aura's school mask (its misc value).
     * @param spellSchoolMask The spell's school mask.
     * @param weaponSchoolMask The caster's melee damage school mask.
     * @param periodic true for a periodic damage aura's amount.
     * @return true when the aura applies.
     */
    bool DonePercentFitsSchool(int32 miscValue, uint32 spellSchoolMask, uint32 weaponSchoolMask, bool periodic);

    /**
     * @brief The spell power a player's hit or tick takes its coefficient share of, by the spell's school.
     *
     * @param schoolMask The spell's school mask.
     * @param schoolSpellPower The spell power of the school mask (UnitCombat::SpellBaseDamageBonusDone).
     * @param physicalDamageDone The flat physical damage-done auras alone.
     * @return `physicalDamageDone` for the physical school alone, `schoolSpellPower` for a mask without the physical
     *         school, and the larger of the two for a mask holding both, as the client takes the largest damage-done
     *         field over the mask's schools.
     */
    int32 SpellPowerBenefit(uint32 schoolMask, int32 schoolSpellPower, int32 physicalDamageDone);

    /**
     * @brief The amount an aura effect of the client data's level scaling holds.
     *
     * The retail server rounds the scaled amount of an aura to the nearest whole number (the retail 4.3.4 sniff, build
     * 15595, 2012-05-28: at level 85 a 584.76 stat aura reads 585, a 4075.6 armor aura 4076, a 44.99 magic resistance
     * aura 45; the client's own tooltip, Spell_C_GetMinMaxPoints, truncates), where a damage or heal effect keeps its
     * integer part and the fraction (#1042).
     *
     * @param scaledBase The effect's scaling coefficient times the level's scaling value.
     * @return `scaledBase` rounded to the nearest whole number, a half away from zero (2.5 gives 3, -2.5 gives -3);
     *         held to the range of int32.
     */
    int32 ScaledAuraPoints(float scaledBase);

    /// The value a mastery effect holds: its bonus coefficient times the player's mastery points, the fraction kept
    /// (8 points at 2.8 a point give 22.4).
    float MasteryAmount(float coefficient, float masteryPoints);

    /// Whether a player's mastery counts: one of the spells whose MASTERY auras he holds (`masteryAuraSpells`) is none
    /// of his class's talent trees' mastery or primary spells (`treeSpells`), so it is his class's Mastery passive. A
    /// tree's own MASTERY aura (a specialization's -6) counts only beside it.
    bool MasteryCounts(std::vector<uint32> const& masteryAuraSpells, std::vector<uint32> const& treeSpells);

    /// The damage one tick of a DoT deals when `percent` of `amount` is spread over `ticks` ticks: the share as an
    /// integer, then divided by the ticks. 0 when the share is below the tick count.
    int32 DotShareTick(float amount, uint32 percent, uint32 ticks);

    /// DotShareTick of a hit a burn is taken from: the `dealt` damage without the target's own damage-taken multiplier
    /// `taken` (the burn's ticks take it again), rounded to the nearest. A `taken` of 0 or less counts as none.
    int32 HitShareTick(uint32 dealt, float taken, uint32 percent, uint32 ticks);

    /// A cooldown after the haste an aura of type MOD_CD_FROM_HASTE (Sanctity of Battle) reads: `cooldownMs` times
    /// the haste multiplier, which is the unit's cast haste (UNIT_MOD_CAST_HASTE: 0.8 at 25% haste), taken to
    /// `percent` of the aura (100 takes the whole haste, 50 half of it: 4500 ms at 0.8 gives 3600 and 4050). Only
    /// haste shortens it: a slow (a multiplier of 1 or more) leaves it as it is, and so does a cooldown of 0 or less
    /// and a `percent` or `multiplier` of 0 or less. The 15595 client reckons the cooldown it shows the same way: it
    /// caps the multiplier at 1 and rounds the product to the nearest millisecond. Never below 0.
    int32 HasteScaledCooldown(int32 cooldownMs, float multiplier, int32 percent);

    /**
     * @brief The healing multiplier a caster's Deep Healing style auras give a heal on a victim.
     *
     * The loop over the caster's SPELL_AURA_MOD_HEALING_DONE_FROM_PCT_HEALTH auras that affect the spell
     * (UnitCombat::SpellHealingBonusDone), moved here unchanged: each aura gives `1 + amount x (1 - health fraction) /
     * 100` for the victim's health now, and a player's mastery keeps its fraction. A heal over time reads it at each
     * tick, not at its application (the retail 4.3.4 sniff, build 15595: Riptide's ticks follow the target's health
     * at the tick).
     *
     * Defined in entities/unit/UnitCombatBonus.cpp, beside the aura reads the combat leaves leave to it.
     *
     * @param caster The healer.
     * @param victim The unit healed.
     * @param spell The healing spell.
     * @return The product of the auras' factors; 1 when the caster holds none that affects the spell.
     */
    float HealingFromHealthPctMultiplier(Unit const& caster, Unit const& victim, SpellEntry const& spell);
}

#endif // MANGOSSERVER_COMBAT_SPELLBONUS_H
