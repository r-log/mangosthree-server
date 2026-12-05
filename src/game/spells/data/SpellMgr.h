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

#ifndef MANGOS_H_SPELLMGR
#define MANGOS_H_SPELLMGR

// For static or at-server-startup loaded spell data
// For more high level function for sSpellStore data

#include <unordered_map>
#include <utility>
#include "Utilities/Errors.h"
#include "Platform/Define.h"
#include <cstring>
#include <functional>
#include "SharedDefines.h"
#include "spells/data/SpellAuraDefines.h"
#include "DBCStructure.h"
#include "data/SkillLevelSpellStore.h"
#include "data/SpellScriptTargetStore.h"

#include <map>
#include <string>
#include <vector>

struct CreatureInfo;
enum class TableReadStatus;

// only used in code
enum SpellCategories
{
    SPELLCATEGORY_HEALTH_MANA_POTIONS = 4,
    SPELLCATEGORY_DEVOUR_MAGIC        = 12,
    SPELLCATEGORY_JUDGEMENT           = 1210,               // Judgement (seal trigger)
};

/**
 * Spell clasification (Taken from comments)
 * \todo Properly document this
 */
enum SpellSpecific
{
    SPELL_NORMAL            = 0,
    SPELL_SEAL              = 1,
    SPELL_BLESSING          = 2,
    SPELL_AURA              = 3,
    SPELL_STING             = 4,
    SPELL_CURSE             = 5,
    SPELL_ASPECT            = 6,
    SPELL_TRACKER           = 7,
    SPELL_WARLOCK_ARMOR     = 8,
    SPELL_MAGE_ARMOR        = 9,
    SPELL_ELEMENTAL_SHIELD  = 10,
    SPELL_MAGE_POLYMORPH    = 11,
    SPELL_POSITIVE_SHOUT    = 12,
    SPELL_JUDGEMENT         = 13,
    SPELL_BATTLE_ELIXIR     = 14,
    SPELL_GUARDIAN_ELIXIR   = 15,
    SPELL_FLASK_ELIXIR      = 16,
    SPELL_PRESENCE          = 17,
    SPELL_HAND              = 18,
    SPELL_WELL_FED          = 19,
    SPELL_FOOD              = 20,
    SPELL_DRINK             = 21,
    SPELL_FOOD_AND_DRINK    = 22,
    SPELL_UA_IMMOLATE       = 23,                           // Unstable Affliction and Immolate
    SPELL_BANE              = 24,                           // Warlock banes (Spells::IsWarlockBane); the other curses are SPELL_CURSE
};

/**
 * Returns the spell-specific classification for the specified spell id.
 */
SpellSpecific GetSpellSpecific(uint32 spellId);

// Different spell properties
inline float GetSpellRadius(SpellRadiusEntry const* radius) { return (radius ? radius->Radius : 0); }

/// The spell a goober game object casts for the spell its template names: the template's own id, or the existing
/// spell that stands in for a dummy one.
uint32 GetGooberCastSpell(uint32 templateSpellId);
/// The aura a hunter's pet casts on itself for the owner's Ferocious Inspiration rank; 0 for any other spell.
uint32 GetFerociousInspirationPetAura(uint32 talentRankSpellId);
/// Whether a mastery proc aura's own case in HandleProcTriggerSpellAuraProc or HandleDummyAuraProc decides its procs,
/// so the generic class-mask check of CanProcFrom is skipped for it.
bool IsCoreHandledMasteryProc(uint32 auraSpellId);
/// The resurrection a Soulstone Resurrection aura grants; 0 for an aura the table does not hold.
uint32 GetSoulstoneResurrectionSpell(uint32 auraSpellId);
/**
 * Returns the cast time a spell's record gives it, before any caster.
 */
uint32 GetSpellCastTime(SpellEntry const* spellInfo);

/**
 * Returns the cast time used when calculating spell coefficient bonuses.
 */
uint32 GetSpellCastTimeForBonus(SpellEntry const* spellProto, DamageEffectType damagetype);

/**
 * Calculates the default spell power coefficient for the specified spell effect type.
 */
float CalculateDefaultCoefficient(SpellEntry const* spellProto, DamageEffectType const damagetype);

struct SpellBonusEntry;

/**
 * The client's multiplier of a scaled effect's spell power coefficient at a caster level: below the scaling row's
 * cast-time level the cast time at that level over the full cast time, interpolated in integer steps; below its nerf
 * level, times the nerf factor rising to 1. 1 at or above both levels and for no row. A level of 0 reads as 1.
 */
float SpellScalingMultiplier(SpellScalingEntry const* scaling, uint32 level);

/**
 * The client's spell power coefficient for `kind` and `damagetype` (periodic for DOT, direct otherwise): the
 * EffectBonusCoefficient of the first of `effects` of that kind, times SpellScalingMultiplier(scaling, level) when
 * `scaling` holds a nonzero coefficient for that effect; 0 when no effect is of the kind.
 * The kinds are the effects the client adds spell power to: damage is SCHOOL_DAMAGE, HEALTH_LEECH, the weapon damage
 * effects but WEAPON_PERCENT_DAMAGE, and an aura effect carrying PERIODIC_DAMAGE, PERIODIC_LEECH, DAMAGE_SHIELD or
 * PROC_TRIGGER_DAMAGE; heal is HEAL, HEAL_MAX_HEALTH, HEAL_MECHANICAL, and an aura effect carrying PERIODIC_HEAL,
 * OBS_MOD_HEALTH, PERIODIC_HEALTH_FUNNEL or PERIODIC_DAMAGE_PERCENT; absorb is an aura effect carrying SCHOOL_ABSORB
 * or MANA_SHIELD. The aura effects are APPLY_AURA, PERSISTENT_AREA_AURA, the area auras and effect 174. Every other
 * effect is never read. `effects` may hold NULL rows; `scaling` may be NULL.
 */
float EffectBonusCoefficient(SpellEffectEntry const* const (&effects)[MAX_EFFECT_INDEX], SpellScalingEntry const* scaling,
                             uint32 level, SpellBonusKind kind, DamageEffectType damagetype);

/**
 * Whether `effect` is of `kind` as EffectBonusCoefficient reads the kinds; `periodic` answers whether it is periodic.
 */
bool IsSpellBonusEffect(SpellEffectEntry const& effect, SpellBonusKind kind, bool& periodic);

/**
 * EffectBonusCoefficient over the three effects and the scaling row of `spellProto`, for a caster at `level`.
 */
float EffectBonusCoefficient(SpellEntry const* spellProto, uint32 level, SpellBonusKind kind, DamageEffectType damagetype);

/**
 * The spell power coefficient that applies: none for a damage kind when `noDoneBonus` (the spell carries
 * SPELL_ATTR_EX3_NO_DONE_BONUS); else `client` when it is nonzero; else, unless `physical`, the part of `row` for
 * `damagetype` (dot_bonus for DOT, direct_bonus otherwise); else 0. `row` may be NULL. `physical`: the amount is
 * damage of the physical school alone; the row never fills in then, its spell power part being the tooltip's term
 * on the spell power (TextSpellPowerCoefficient).
 */
float SpellPowerCoefficient(float client, SpellBonusEntry const* row, SpellBonusKind kind, DamageEffectType damagetype,
                            bool noDoneBonus, bool physical);

/**
 * The tooltip's spell power term of a physical-school damage spell: the part of `row` for `damagetype` (dot_bonus for
 * DOT, direct_bonus otherwise); 0 without a row or when `noDoneBonus`.
 */
float TextSpellPowerCoefficient(SpellBonusEntry const* row, DamageEffectType damagetype, bool noDoneBonus);

/**
 * The spell power coefficient that applies to a pet's spell: none for a damage kind when `noDoneBonus`; else `row`, the
 * spell_bonus_data row's part, when it is nonzero; else `client`, the spell's EffectBonusCoefficient for the kind at the
 * pet's level, when it is nonzero; else `castTimeDefault`, CalculateDefaultCoefficient.
 */
float PetSpellPowerCoefficient(float row, float client, float castTimeDefault, SpellBonusKind kind, bool noDoneBonus);

/**
 * Whether the client adds attack power to the hits of `damagetype` (periodic for DOT, direct otherwise) of a spell
 * with `effects`: `noDoneBonus` (the spell carries SPELL_ATTR_EX3_NO_DONE_BONUS) is false and one of `effects` is a
 * damage effect of the client's kinds for that type. Direct: SCHOOL_DAMAGE, HEALTH_LEECH, WEAPON_DAMAGE_NOSCHOOL,
 * WEAPON_DAMAGE, NORMALIZED_WEAPON_DMG, and an aura effect carrying DAMAGE_SHIELD or PROC_TRIGGER_DAMAGE; periodic: an
 * aura effect carrying PERIODIC_DAMAGE or PERIODIC_LEECH (the damage kind of EffectBonusCoefficient).
 * WEAPON_PERCENT_DAMAGE never counts; a heal or an absorb is never one. `effects` may hold NULL rows.
 */
bool SpellTakesAttackPower(SpellEffectEntry const* const (&effects)[MAX_EFFECT_INDEX], DamageEffectType damagetype,
                           bool noDoneBonus);

/**
 * SpellTakesAttackPower over the three effects of `spellProto` and its SPELL_ATTR_EX3_NO_DONE_BONUS.
 */
bool SpellTakesAttackPower(SpellEntry const* spellProto, DamageEffectType damagetype);

/**
 * The attack-power coefficient that applies to a hit of `damagetype`: none when `clientData` and `noDoneBonus` (the
 * spell carries SPELL_ATTR_EX3_NO_DONE_BONUS); else `coefficient`, Spell.dbc's m_spellCoefficient, when `clientData`
 * and `takesAttackPower` hold and it is above 0; else the part of `row` for `damagetype` (ap_dot_bonus for DOT, ap_bonus
 * otherwise); else 0. A row fills in where the client's value does not apply and never beats it. `row` may be NULL.
 * Callers pass `clientData` for a player's damage only: the client adds the field to no heal, absorb or pet spell.
 */
float AttackPowerCoefficient(float coefficient, bool takesAttackPower, SpellBonusEntry const* row,
                             DamageEffectType damagetype, bool clientData, bool noDoneBonus);

/**
 * AttackPowerCoefficient over the Coefficient of `spellProto`, SpellTakesAttackPower(spellProto, damagetype) and its
 * SPELL_ATTR_EX3_NO_DONE_BONUS.
 */
float AttackPowerCoefficient(SpellEntry const* spellProto, SpellBonusEntry const* row, DamageEffectType damagetype,
                             bool clientData);

inline float GetSpellMinRange(SpellRangeEntry const* range, bool friendly = false)
{
    if (!range)
    {
        return 0;
    }
    return (friendly ? range->RangeMin_1 : range->RangeMin_0);
}

inline float GetSpellMaxRange(SpellRangeEntry const* range, bool friendly = false)
{
    if (!range)
    {
        return 0;
    }
    return (friendly ? range->RangeMax_1 : range->RangeMax_0);
}

inline uint32 GetSpellRecoveryTime(SpellEntry const *spellInfo)
{
    if (SpellCooldownsEntry const* cooldowns = spellInfo->GetSpellCooldowns())
    {
        return cooldowns->RecoveryTime > cooldowns->CategoryRecoveryTime ? cooldowns->RecoveryTime : cooldowns->CategoryRecoveryTime;
    }
    return 0;
}

/**
 * Returns the base duration of the specified spell.
 */
int32 GetSpellDuration(SpellEntry const* spellInfo);

/**
 * Returns the maximum duration of the specified spell.
 */
int32 GetSpellMaxDuration(SpellEntry const* spellInfo);

/**
 * Returns the maximum number of aura ticks produced by the specified spell.
 */
uint16 GetSpellAuraMaxTicks(SpellEntry const* spellInfo);

/**
 * Returns the maximum number of aura ticks produced by the specified spell id.
 */
uint16 GetSpellAuraMaxTicks(uint32 spellId);

/**
 * Returns the weapon attack type used by the specified spell.
 */
WeaponAttackType GetWeaponAttackType(SpellEntry const* spellInfo);

inline bool IsSpellHaveEffect(SpellEntry const* spellInfo, SpellEffects effect)
{
    for (int i = 0; i < MAX_EFFECT_INDEX; ++i)
    {
        if (SpellEffectEntry const* effectEntry = spellInfo->GetSpellEffect(SpellEffectIndex(i)))
            if (SpellEffects(effectEntry->Effect) == effect)
            {
                return true;
            }
    }
    return false;
}

inline bool IsAuraApplyEffect(SpellEntry const* spellInfo, SpellEffectIndex effecIdx)
{
    SpellEffectEntry const* spellEffect = spellInfo->GetSpellEffect(SpellEffectIndex(effecIdx));
    if (!spellEffect)
    {
        return false;
    }

    switch (spellEffect->Effect)
    {
        case SPELL_EFFECT_APPLY_AURA:
        case SPELL_EFFECT_APPLY_AREA_AURA_PARTY:
        case SPELL_EFFECT_APPLY_AREA_AURA_RAID:
        case SPELL_EFFECT_APPLY_AREA_AURA_PET:
        case SPELL_EFFECT_APPLY_AREA_AURA_FRIEND:
        case SPELL_EFFECT_APPLY_AREA_AURA_ENEMY:
        case SPELL_EFFECT_APPLY_AREA_AURA_OWNER:
            return true;
    }
    return false;
}

inline bool IsSpellAppliesAura(SpellEntry const* spellInfo, uint32 effectMask = ((1 << EFFECT_INDEX_0) | (1 << EFFECT_INDEX_1) | (1 << EFFECT_INDEX_2)))
{
    for (int i = 0; i < MAX_EFFECT_INDEX; ++i)
        if (effectMask & (1 << i))
            if (IsAuraApplyEffect(spellInfo, SpellEffectIndex(i)))
            {
                return true;
            }

    return false;
}

inline bool IsEffectHandledOnDelayedSpellLaunch(SpellEntry const* spellInfo, SpellEffectIndex effecIdx)
{
    SpellEffectEntry const* effectEntry = spellInfo->GetSpellEffect(effecIdx);
    if (!effectEntry)
    {
        return false;
    }
    switch (effectEntry->Effect)
    {
        case SPELL_EFFECT_SCHOOL_DAMAGE:
        case SPELL_EFFECT_WEAPON_DAMAGE_NOSCHOOL:
        case SPELL_EFFECT_WEAPON_PERCENT_DAMAGE:
        case SPELL_EFFECT_WEAPON_DAMAGE:
        case SPELL_EFFECT_NORMALIZED_WEAPON_DMG:
            return true;
        default:
            return false;
    }
}

inline bool IsPeriodicRegenerateEffect(SpellEntry const* spellInfo, SpellEffectIndex effecIdx)
{
    SpellEffectEntry const* effectEntry = spellInfo->GetSpellEffect(effecIdx);
    if (!effectEntry)
    {
        return false;
    }

    switch (AuraType(effectEntry->EffectAura))
    {
        case SPELL_AURA_PERIODIC_ENERGIZE:
        case SPELL_AURA_PERIODIC_HEAL:
        case SPELL_AURA_PERIODIC_HEALTH_FUNNEL:
            return true;
        default:
            return false;
    }
}

bool IsCastEndProcModifierAura(SpellEntry const* spellInfo, SpellEffectIndex effecIdx, SpellEntry const* procSpell);

/// Whether the effect `effIndex` of `modifier` is a cost modifier (a flat or percent SPELLMOD_COST modifier below 0)
/// that makes `spell` cheaper: `spell` is of the modifier's family and in the effect's class mask, and its data gives
/// it a mana cost above 0 (a flat mana cost or a percent of base mana). False for a spell with no class options, no
/// mana cost or a cost in another power.
bool IsCostReducedByModifier(SpellEntry const* modifier, SpellEffectIndex effIndex, SpellEntry const* spell);

inline bool IsSpellHaveAura(SpellEntry const* spellInfo, AuraType aura, uint32 effectMask = (1 << EFFECT_INDEX_0) | (1 << EFFECT_INDEX_1) | (1 << EFFECT_INDEX_2))
{
    for (int i = 0; i < MAX_EFFECT_INDEX; ++i)
        if (effectMask & (1 << i))
            if (SpellEffectEntry const* effectEntry = spellInfo->GetSpellEffect(SpellEffectIndex(i)))
                if (AuraType(effectEntry->EffectAura) == aura)
                {
                    return true;
                }
    return false;
}

inline bool IsSpellLastAuraEffect(SpellEntry const* spellInfo, SpellEffectIndex effecIdx)
{
    for (int i = effecIdx + 1; i < MAX_EFFECT_INDEX; ++i)
    {
        if (SpellEffectEntry const* effectEntry = spellInfo->GetSpellEffect(SpellEffectIndex(i)))
            if (effectEntry->EffectAura)
            {
                return false;
            }
    }

    return true;
}

/**
 * Checks whether two auras are prevented from stacking because of their aura definitions.
 */
bool IsNoStackAuraDueToAura(uint32 spellId_1, uint32 spellId_2);

inline bool IsSealSpell(SpellEntry const* spellInfo)
{
    SpellEffectEntry const* spellEffect = spellInfo->GetSpellEffect(EFFECT_INDEX_0);
    //Collection of all the seal family flags. No other paladin spell has any of those.
    return spellInfo->IsFitToFamily(SPELLFAMILY_PALADIN, UI64LIT(0x26000C000A000000)) &&
        // avoid counting target triggered effect as seal for avoid remove it or seal by it.
        spellEffect && spellEffect->ImplicitTarget_0 == TARGET_SELF;
}

inline bool IsElementalShield(SpellEntry const* spellInfo)
{
    SpellClassOptionsEntry const* classOptions = spellInfo->GetSpellClassOptions();
    // family flags 10 (Lightning), 42 (Earth), 37 (Water), proc shield from T2 8 pieces bonus
    return (classOptions && classOptions->SpellClassMask & UI64LIT(0x42000000400)) || spellInfo->ID == 23552;
}

inline bool IsExplicitDiscoverySpell(SpellEntry const* spellInfo)
{
    SpellEffectEntry const* spellEffect0 = spellInfo->GetSpellEffect(EFFECT_INDEX_0);
    SpellEffectEntry const* spellEffect1 = spellInfo->GetSpellEffect(EFFECT_INDEX_1);
    return ((spellEffect0 && (spellEffect0->Effect == SPELL_EFFECT_CREATE_RANDOM_ITEM ||
        spellEffect0->Effect == SPELL_EFFECT_CREATE_ITEM_2) &&
        (spellEffect1 && spellEffect1->Effect == SPELL_EFFECT_SCRIPT_EFFECT)) ||
        spellInfo->ID == 64323);                         // Book of Glyph Mastery (Effect0==SPELL_EFFECT_SCRIPT_EFFECT without any other data)
}

inline bool IsLootCraftingSpell(SpellEntry const* spellInfo)
{
    SpellEffectEntry const* spellEffect0 = spellInfo->GetSpellEffect(EFFECT_INDEX_0);
    if (!spellEffect0)
    {
        return false;
    }

    SpellTotemsEntry const* totems = spellInfo->GetSpellTotems();

    return ((spellEffect0->Effect == SPELL_EFFECT_CREATE_RANDOM_ITEM) ||
        // different random cards from Inscription (121==Virtuoso Inking Set category) or without explicit item or explicit spells
        ((spellEffect0->Effect == SPELL_EFFECT_CREATE_ITEM_2) && ((totems && totems->RequiredTotemCategoryID[0] != 0) || (spellEffect0->EffectItemType == 0))) ||
        (spellInfo->ID == 62941));
}

/**
 * Compares two aura ranks and returns their relative ordering.
 */
int32 CompareAuraRanks(uint32 spellId_1, uint32 spellId_2);

// order from less to more strict
bool IsSingleFromSpellSpecificPerTargetPerCaster(SpellSpecific spellSpec1, SpellSpecific spellSpec2);
/**
 * Checks whether two spell specifics are restricted to a single ranked aura per target.
 */
bool IsSingleFromSpellSpecificSpellRanksPerTarget(SpellSpecific spellSpec1, SpellSpecific spellSpec2);

/**
 * Checks whether two spell specifics are restricted to a single aura per target.
 */
bool IsSingleFromSpellSpecificPerTarget(SpellSpecific spellSpec1, SpellSpecific spellSpec2);

/**
 * Checks whether the specified spell id is passive.
 */
bool IsPassiveSpell(uint32 spellId);

/**
 * Checks whether the specified spell entry is passive.
 */
bool IsPassiveSpell(SpellEntry const* spellProto);

inline bool IsPassiveSpellStackableWithRanks(SpellEntry const* spellProto)
{
    MANGOS_ASSERT(IsPassiveSpell(spellProto));
    return !IsSpellHaveEffect(spellProto, SPELL_EFFECT_APPLY_AURA);
}

inline bool IsSpellRemoveAllMovementAndControlLossEffects(SpellEntry const* spellProto)
{
    SpellEffectEntry const* spellEffect0 = spellProto->GetSpellEffect(EFFECT_INDEX_0);
    if (!spellEffect0)
    {
        return false;
    }

    return spellEffect0->EffectAura == SPELL_AURA_MECHANIC_IMMUNITY &&
        spellEffect0->EffectMiscValue_0 == 1 &&
        spellProto->GetEffectApplyAuraNameByIndex(EFFECT_INDEX_1) == SPELL_AURA_NONE &&
        spellProto->GetEffectApplyAuraNameByIndex(EFFECT_INDEX_2) == SPELL_AURA_NONE &&
        spellProto->HasAttribute(SPELL_ATTR_EX_DISPEL_AURAS_ON_IMMUNITY)/* && -- all above selected spells have SPELL_ATTR_EX5_* mask
        ((spellProto->AttributesEx5 &
            (SPELL_ATTR_EX5_USABLE_WHILE_CONFUSED|SPELL_ATTR_EX5_USABLE_WHILE_FEARED|SPELL_ATTR_EX5_USABLE_WHILE_STUNNED)) ==
            (SPELL_ATTR_EX5_USABLE_WHILE_CONFUSED|SPELL_ATTR_EX5_USABLE_WHILE_FEARED|SPELL_ATTR_EX5_USABLE_WHILE_STUNNED))*/;
}

inline bool IsDeathOnlySpell(SpellEntry const* spellInfo)
{
    return spellInfo->HasAttribute(SPELL_ATTR_EX3_CAST_ON_DEAD) || spellInfo->ID == 2584;
}

inline bool IsDeathPersistentSpell(SpellEntry const* spellInfo)
{
    return spellInfo->HasAttribute(SPELL_ATTR_EX3_DEATH_PERSISTENT);
}

inline bool IsNonCombatSpell(SpellEntry const* spellInfo)
{
    return spellInfo->HasAttribute(SPELL_ATTR_CANT_USED_IN_COMBAT);
}

/**
 * Checks whether the specified spell id is considered positive.
 */
bool IsPositiveSpell(uint32 spellId);

/**
 * Checks whether the specified spell entry is considered positive.
 */
bool IsPositiveSpell(SpellEntry const* spellproto);

/**
 * Checks whether the specified spell effect is considered positive.
 */
bool IsPositiveEffect(SpellEntry const* spellInfo, SpellEffectIndex effIndex);

/**
 * Checks whether the target descriptors represent a positive target selection.
 */
bool IsPositiveTarget(uint32 targetA, uint32 targetB);

/**
 * Checks whether the target descriptor is explicitly positive.
 */
bool IsExplicitPositiveTarget(uint32 targetA);

/**
 * Checks whether the target descriptor is explicitly negative.
 */
bool IsExplicitNegativeTarget(uint32 targetA);

/**
 * Checks whether the spell is limited to a single target.
 */
bool IsSingleTargetSpell(SpellEntry const* spellInfo);

/**
 * Checks whether two spells should be treated as sharing a single-target restriction.
 */
bool IsSingleTargetSpells(SpellEntry const* spellInfo1, SpellEntry const* spellInfo2);

inline bool IsCasterSourceTarget(uint32 target)
{
    switch (target)
    {
        case TARGET_SELF:
        case TARGET_PET:
        case TARGET_ALL_PARTY_AROUND_CASTER:
        case TARGET_IN_FRONT_OF_CASTER:
        case TARGET_MASTER:
        case TARGET_MINION:
        case TARGET_ALL_PARTY:
        case TARGET_ALL_PARTY_AROUND_CASTER_2:
        case TARGET_SELF_FISHING:
        case TARGET_TOTEM_EARTH:
        case TARGET_TOTEM_WATER:
        case TARGET_TOTEM_AIR:
        case TARGET_TOTEM_FIRE:
        case TARGET_AREAEFFECT_GO_AROUND_DEST:
        case TARGET_ALL_RAID_AROUND_CASTER:
        case TARGET_SELF2:
        case TARGET_DIRECTLY_FORWARD:
        case TARGET_NONCOMBAT_PET:
        case TARGET_IN_FRONT_OF_CASTER_30:
            return true;
        default:
            break;
    }
    return false;
}

inline bool IsSpellWithCasterSourceTargetsOnly(SpellEntry const* spellInfo)
{
    for (int i = 0; i < MAX_EFFECT_INDEX; ++i)
    {
        SpellEffectEntry const* effectEntry = spellInfo->GetSpellEffect(SpellEffectIndex(i));
        if (!effectEntry)
        {
            continue;
        }

        uint32 targetA = effectEntry->ImplicitTarget_0;
        if (targetA && !IsCasterSourceTarget(targetA))
        {
            return false;
        }

        uint32 targetB = effectEntry->ImplicitTarget_1;
        if (targetB && !IsCasterSourceTarget(targetB))
        {
            return false;
        }

        if (!targetA && !targetB)
        {
            return false;
        }
    }
    return true;
}

inline bool IsPointEffectTarget(Targets target)
{
    switch (target)
    {
        case TARGET_INNKEEPER_COORDINATES:
        case TARGET_TABLE_X_Y_Z_COORDINATES:
        case TARGET_CASTER_COORDINATES:
        case TARGET_SCRIPT_COORDINATES:
        case TARGET_CURRENT_ENEMY_COORDINATES:
        case TARGET_DUELVSPLAYER_COORDINATES:
        case TARGET_DYNAMIC_OBJECT_COORDINATES:
        case TARGET_POINT_AT_NORTH:
        case TARGET_POINT_AT_SOUTH:
        case TARGET_POINT_AT_EAST:
        case TARGET_POINT_AT_WEST:
        case TARGET_POINT_AT_NE:
        case TARGET_POINT_AT_NW:
        case TARGET_POINT_AT_SE:
        case TARGET_POINT_AT_SW:
            return true;
        default:
            break;
    }
    return false;
}

inline bool IsAreaEffectPossitiveTarget(Targets target)
{
    switch (target)
    {
        case TARGET_ALL_PARTY_AROUND_CASTER:
        case TARGET_ALL_FRIENDLY_UNITS_AROUND_CASTER:
        case TARGET_ALL_FRIENDLY_UNITS_IN_AREA:
        case TARGET_ALL_PARTY:
        case TARGET_ALL_PARTY_AROUND_CASTER_2:
        case TARGET_AREAEFFECT_PARTY:
        case TARGET_ALL_RAID_AROUND_CASTER:
        case TARGET_AREAEFFECT_PARTY_AND_CLASS:
            return true;
        default:
            break;
    }
    return false;
}

inline bool IsAreaEffectTarget(Targets target)
{
    switch (target)
    {
        case TARGET_AREAEFFECT_INSTANT:
        case TARGET_AREAEFFECT_CUSTOM:
        case TARGET_ALL_ENEMY_IN_AREA:
        case TARGET_ALL_ENEMY_IN_AREA_INSTANT:
        case TARGET_ALL_PARTY_AROUND_CASTER:
        case TARGET_IN_FRONT_OF_CASTER:
        case TARGET_ALL_ENEMY_IN_AREA_CHANNELED:
        case TARGET_ALL_FRIENDLY_UNITS_AROUND_CASTER:
        case TARGET_ALL_FRIENDLY_UNITS_IN_AREA:
        case TARGET_ALL_PARTY:
        case TARGET_ALL_PARTY_AROUND_CASTER_2:
        case TARGET_AREAEFFECT_PARTY:
        case TARGET_AREAEFFECT_GO_AROUND_DEST:
        case TARGET_ALL_RAID_AROUND_CASTER:
        case TARGET_AREAEFFECT_PARTY_AND_CLASS:
        case TARGET_IN_FRONT_OF_CASTER_30:
            return true;
        default:
            break;
    }
    return false;
}

inline bool IsAreaOfEffectSpell(SpellEntry const* spellInfo)
{
    SpellEffectEntry const* effectEntry = spellInfo->GetSpellEffect(EFFECT_INDEX_0);
    if (effectEntry && (IsAreaEffectTarget(Targets(effectEntry->ImplicitTarget_0)) || IsAreaEffectTarget(Targets(effectEntry->ImplicitTarget_1))))
    {
        return true;
    }
    effectEntry = spellInfo->GetSpellEffect(EFFECT_INDEX_1);
    if (effectEntry && (IsAreaEffectTarget(Targets(effectEntry->ImplicitTarget_0)) || IsAreaEffectTarget(Targets(effectEntry->ImplicitTarget_1))))
    {
        return true;
    }
    effectEntry = spellInfo->GetSpellEffect(EFFECT_INDEX_2);
    if (effectEntry && (IsAreaEffectTarget(Targets(effectEntry->ImplicitTarget_0)) || IsAreaEffectTarget(Targets(effectEntry->ImplicitTarget_1))))
    {
        return true;
    }
    return false;
}

inline bool IsAreaAuraEffect(uint32 effect)
{
    if (effect == SPELL_EFFECT_APPLY_AREA_AURA_PARTY    ||
            effect == SPELL_EFFECT_APPLY_AREA_AURA_RAID     ||
            effect == SPELL_EFFECT_APPLY_AREA_AURA_FRIEND   ||
            effect == SPELL_EFFECT_APPLY_AREA_AURA_ENEMY    ||
            effect == SPELL_EFFECT_APPLY_AREA_AURA_PET      ||
            effect == SPELL_EFFECT_APPLY_AREA_AURA_OWNER)
            {
                return true;
            }
    return false;
}

inline bool HasAreaAuraEffect(SpellEntry const* spellInfo)
{
    for (int32 i = 0; i < MAX_EFFECT_INDEX; ++i)
    {
        SpellEffectEntry const* effectEntry = spellInfo->GetSpellEffect(SpellEffectIndex(i));
        if (!effectEntry)
        {
            continue;
        }
        if (IsAreaAuraEffect(effectEntry->Effect))
        {
            return true;
        }
    }
    return false;
}

inline bool HasAuraWithTriggerEffect(SpellEntry const* spellInfo)
{
    for (int32 i = 0; i < MAX_EFFECT_INDEX; ++i)
    {
        SpellEffectEntry const* effectEntry = spellInfo->GetSpellEffect(SpellEffectIndex(i));
        if (!effectEntry)
        {
            continue;
        }

        switch(effectEntry->Effect)
        {
            case SPELL_AURA_PERIODIC_TRIGGER_SPELL:
            case SPELL_AURA_PROC_TRIGGER_SPELL:
            case SPELL_AURA_PROC_TRIGGER_DAMAGE:
            case SPELL_AURA_PROC_TRIGGER_SPELL_WITH_VALUE:
                return true;
        }
    }
    return false;
}

inline bool IsOnlySelfTargeting(SpellEntry const* spellInfo)
{
    for (int32 i = 0; i < MAX_EFFECT_INDEX; ++i)
    {
        SpellEffectEntry const* effectEntry = spellInfo->GetSpellEffect(SpellEffectIndex(i));
        if (!effectEntry)
        {
            continue;
        }

        switch (effectEntry->ImplicitTarget_0)
        {
            case TARGET_SELF:
            case TARGET_SELF2:
                break;
            default:
                return false;
        }
        switch (effectEntry->ImplicitTarget_1)
        {
            case TARGET_SELF:
            case TARGET_SELF2:
            case TARGET_NONE:
                break;
            default:
                return false;
        }
    }
    return true;
}

inline bool IsDispelSpell(SpellEntry const* spellInfo)
{
    return IsSpellHaveEffect(spellInfo, SPELL_EFFECT_DISPEL);
}

inline bool isSpellBreakStealth(SpellEntry const* spellInfo)
{
    return !spellInfo->HasAttribute(SPELL_ATTR_EX_NOT_BREAK_STEALTH);
}

inline bool IsAutoRepeatRangedSpell(SpellEntry const* spellInfo)
{
    return spellInfo->HasAttribute(SPELL_ATTR_RANGED) && spellInfo->HasAttribute(SPELL_ATTR_EX2_AUTOREPEAT_FLAG);
}

/**
 * Returns the cast error produced when attempting to cast a spell in the specified form.
 */
SpellCastResult GetErrorAtShapeshiftedCast(SpellEntry const* spellInfo, uint32 form);

inline bool IsChanneledSpell(SpellEntry const* spellInfo)
{
    return spellInfo->HasAttribute(SPELL_ATTR_EX_CHANNELED_1) || spellInfo->HasAttribute(SPELL_ATTR_EX_CHANNELED_2);
}

inline bool IsNeedCastSpellAtFormApply(SpellEntry const* spellInfo, ShapeshiftForm form)
{
    if ((!spellInfo->HasAttribute(SPELL_ATTR_PASSIVE) && !spellInfo->HasAttribute(SPELL_ATTR_UNK7)) || !form)
    {
        return false;
    }

    SpellShapeshiftEntry const* shapeShift = spellInfo->GetSpellShapeshift();
    if (!shapeShift)
    {
        return false;
    }

    // passive spells with SPELL_ATTR_EX2_NOT_NEED_SHAPESHIFT are already active without shapeshift, do no recast!
    return (shapeShift->ShapeshiftMask_0 & (1<<(form-1)) && !(spellInfo->AttributesExB & SPELL_ATTR_EX2_NOT_NEED_SHAPESHIFT));
}

inline bool IsNeedCastSpellAtOutdoor(SpellEntry const* spellInfo)
{
    return (spellInfo->HasAttribute(SPELL_ATTR_OUTDOORS_ONLY) && spellInfo->HasAttribute(SPELL_ATTR_PASSIVE));
}

inline bool NeedsComboPoints(SpellEntry const* spellInfo)
{
    return spellInfo->HasAttribute(SPELL_ATTR_EX_REQ_TARGET_COMBO_POINTS) || spellInfo->HasAttribute(SPELL_ATTR_EX_REQ_COMBO_POINTS);
}

inline SpellSchoolMask GetSpellSchoolMask(SpellEntry const* spellInfo)
{
    return SpellSchoolMask(spellInfo->SchoolMask);
}

inline uint32 GetSpellMechanicMask(SpellEntry const* spellInfo, uint32 effectMask)
{
    uint32 mask = 0;
    if (uint32 mech = spellInfo->GetMechanic())
    {
        mask |= 1 << (mech - 1);
    }

    for (uint32 i = 0; i < MAX_EFFECT_INDEX; ++i)
    {
        if (!(effectMask & (1 << i)))
        {
            continue;
        }

        SpellEffectEntry const* effectEntry = spellInfo->GetSpellEffect(SpellEffectIndex(i));
        if (!effectEntry)
        {
            continue;
        }

        if (effectEntry->EffectMechanic)
        {
            mask |= 1 << (effectEntry->EffectMechanic - 1);
        }
    }

    return mask;
}

inline uint32 GetAllSpellMechanicMask(SpellEntry const* spellInfo)
{
    SpellCategoriesEntry const* spellCategory = spellInfo->GetSpellCategories();
    uint32 mask = 0;
    if (spellCategory && spellCategory->Mechanic)
    {
        mask |= 1 << (spellCategory->Mechanic - 1);
    }

    for (int i = 0; i < MAX_EFFECT_INDEX; ++i)
    {
        SpellEffectEntry const* effectEntry = spellInfo->GetSpellEffect(SpellEffectIndex(i));
        if (effectEntry && effectEntry->EffectMechanic)
        {
            mask |= 1 << (effectEntry->EffectMechanic-1);
        }
    }

    return mask;
}

inline Mechanics GetEffectMechanic(SpellEntry const* spellInfo, SpellEffectIndex effect)
{
    SpellEffectEntry const* effectEntry = spellInfo->GetSpellEffect(SpellEffectIndex(effect));
    if (effectEntry && effectEntry->EffectMechanic)
    {
        return Mechanics(effectEntry->EffectMechanic);
    }
    SpellCategoriesEntry const* spellCategory = spellInfo->GetSpellCategories();
    if (spellCategory && spellCategory->Mechanic)
    {
        return Mechanics(spellCategory->Mechanic);
    }
    return MECHANIC_NONE;
}

inline uint32 GetDispellMask(DispelType dispel)
{
    // If dispell all
    if (dispel == DISPEL_ALL)
    {
        return DISPEL_ALL_MASK;
    }
    else
    {
        return (1 << dispel);
    }
}

// Diminishing Returns interaction with spells
DiminishingGroup GetDiminishingReturnsGroupForSpell(SpellEntry const* spellproto, bool triggered);
/**
 * Checks whether the specified diminishing returns group has a limited duration.
 */
bool IsDiminishingReturnsGroupDurationLimited(DiminishingGroup group);

/**
 * Returns the diminishing returns behavior type for the specified group.
 */
DiminishingReturnsType GetDiminishingReturnsGroupType(DiminishingGroup group);
int32 GetDiminishingReturnsLimitDuration(DiminishingGroup group, SpellEntry const* spellproto);

/// The group a control effect of `spellproto` whose own group is `own` also counts in on its target:
/// DIMINISHING_SHARED for a spell of SharesDiminishingReturns that has a group of its own, on a player target
/// (`targetIsPlayer`); DIMINISHING_NONE for any other spell or target.
DiminishingGroup GetSharedDiminishingGroup(SpellEntry const* spellproto, DiminishingGroup own, bool targetIsPlayer);

SpellEntry const* GetSpellEntryByDifficulty(uint32 id, Difficulty difficulty, bool isRaid);

/// The mastery coefficient of one effect of a mastery spell: its EffectBonusCoefficient when the spell carries
/// SPELL_ATTR_EX8_MASTERY and the effect's base points are 0; 0 otherwise.
float MasteryCoefficient(SpellEntry const* spellProto, SpellEffectEntry const* effect);
/**
 * Spell proc event related declarations (accessed using SpellMgr functions) (Taken from comments)
 */
enum ProcFlags
{
    PROC_FLAG_NONE                          = 0x00000000,

    PROC_FLAG_KILLED                        = 0x00000001,   // 00 Killed by aggressor
    PROC_FLAG_KILL                          = 0x00000002,   // 01 Kill target (in most cases need XP/Honor reward, see Unit::IsTriggeredAtSpellProcEvent for additinoal check)

    PROC_FLAG_SUCCESSFUL_MELEE_HIT          = 0x00000004,   // 02 Successful melee auto attack
    PROC_FLAG_TAKEN_MELEE_HIT               = 0x00000008,   // 03 Taken damage from melee auto attack hit

    PROC_FLAG_SUCCESSFUL_MELEE_SPELL_HIT    = 0x00000010,   // 04 Successful attack by Spell that use melee weapon
    PROC_FLAG_TAKEN_MELEE_SPELL_HIT         = 0x00000020,   // 05 Taken damage by Spell that use melee weapon

    PROC_FLAG_SUCCESSFUL_RANGED_HIT         = 0x00000040,   // 06 Successful Ranged auto attack
    PROC_FLAG_TAKEN_RANGED_HIT              = 0x00000080,   // 07 Taken damage from ranged auto attack

    PROC_FLAG_SUCCESSFUL_RANGED_SPELL_HIT   = 0x00000100,   // 08 Successful Ranged attack by Spell that use ranged weapon
    PROC_FLAG_TAKEN_RANGED_SPELL_HIT        = 0x00000200,   // 09 Taken damage by Spell that use ranged weapon

    PROC_FLAG_SUCCESSFUL_POSITIVE_AOE_HIT   = 0x00000400,   // 10 Successful AoE (not 100% shure unused)
    PROC_FLAG_TAKEN_POSITIVE_AOE            = 0x00000800,   // 11 Taken AoE      (not 100% shure unused)

    PROC_FLAG_SUCCESSFUL_AOE_SPELL_HIT      = 0x00001000,   // 12 Successful AoE damage spell hit (not 100% shure unused)
    PROC_FLAG_TAKEN_AOE_SPELL_HIT           = 0x00002000,   // 13 Taken AoE damage spell hit      (not 100% shure unused)

    PROC_FLAG_SUCCESSFUL_POSITIVE_SPELL     = 0x00004000,   // 14 Successful cast positive spell (by default only on healing)
    PROC_FLAG_TAKEN_POSITIVE_SPELL          = 0x00008000,   // 15 Taken positive spell hit (by default only on healing)

    PROC_FLAG_SUCCESSFUL_NEGATIVE_SPELL_HIT = 0x00010000,   // 16 Successful negative spell cast (by default only on damage)
    PROC_FLAG_TAKEN_NEGATIVE_SPELL_HIT      = 0x00020000,   // 17 Taken negative spell (by default only on damage)

    PROC_FLAG_ON_DO_PERIODIC                = 0x00040000,   // 18 Successful do periodic (damage / healing, determined by PROC_EX_PERIODIC_POSITIVE or negative if no procEx)
    PROC_FLAG_ON_TAKE_PERIODIC              = 0x00080000,   // 19 Taken spell periodic (damage / healing, determined by PROC_EX_PERIODIC_POSITIVE or negative if no procEx)

    PROC_FLAG_TAKEN_ANY_DAMAGE              = 0x00100000,   // 20 Taken any damage
    PROC_FLAG_ON_TRAP_ACTIVATION            = 0x00200000,   // 21 On trap activation

    PROC_FLAG_TAKEN_OFFHAND_HIT             = 0x00400000,   // 22 Taken off-hand melee attacks(not used)
    PROC_FLAG_SUCCESSFUL_OFFHAND_HIT        = 0x00800000,   // 23 Successful off-hand melee attacks

    PROC_FLAG_ON_DEATH                      = 0x01000000,   // 24 On death
    PROC_FLAG_ON_JUMP                       = 0x02000000,   // 25 On jump

    PROC_FLAG_UNK26                         = 0x04000000,   // 26 not used
    PROC_FLAG_UNK27                         = 0x08000000,   // 27 not used

    PROC_FLAG_UNK28                         = 0x10000000,   // 28 not used
    PROC_FLAG_UNK29                         = 0x20000000,   // 29 not used

    PROC_FLAG_UNK30                         = 0x40000000,   // 30 not used
    PROC_FLAG_UNK31                         = 0x80000000,   // 31 not used
};

/// Proc flags for a melee based trigger
#define MELEE_BASED_TRIGGER_MASK (PROC_FLAG_SUCCESSFUL_MELEE_HIT        | \
                                  PROC_FLAG_TAKEN_MELEE_HIT             | \
                                  PROC_FLAG_SUCCESSFUL_MELEE_SPELL_HIT  | \
                                  PROC_FLAG_TAKEN_MELEE_SPELL_HIT       | \
                                  PROC_FLAG_SUCCESSFUL_RANGED_HIT       | \
                                  PROC_FLAG_TAKEN_RANGED_HIT            | \
                                  PROC_FLAG_SUCCESSFUL_RANGED_SPELL_HIT | \
                                  PROC_FLAG_TAKEN_RANGED_SPELL_HIT)

/**
 * Proc flags mask for a negative trigger
 * \todo What is negative in this case?
 */
#define NEGATIVE_TRIGGER_MASK (MELEE_BASED_TRIGGER_MASK                | \
                               PROC_FLAG_SUCCESSFUL_AOE_SPELL_HIT      | \
                               PROC_FLAG_TAKEN_AOE_SPELL_HIT           | \
                               PROC_FLAG_SUCCESSFUL_NEGATIVE_SPELL_HIT | \
                               PROC_FLAG_TAKEN_NEGATIVE_SPELL_HIT)

#define SPELL_CAST_TRIGGER_MASK (PROC_FLAG_SUCCESSFUL_MELEE_SPELL_HIT    | \
                                 PROC_FLAG_SUCCESSFUL_RANGED_HIT         | \
                                 PROC_FLAG_SUCCESSFUL_RANGED_SPELL_HIT   | \
                                 PROC_FLAG_SUCCESSFUL_POSITIVE_AOE_HIT   | \
                                 PROC_FLAG_SUCCESSFUL_AOE_SPELL_HIT      | \
                                 PROC_FLAG_SUCCESSFUL_POSITIVE_SPELL     | \
                                 PROC_FLAG_SUCCESSFUL_NEGATIVE_SPELL_HIT)
enum ProcFlagsEx
{
    /// If none can trigger on Hit/Crit only (passive spells MUST defined by SpellFamily flag)
    PROC_EX_NONE                = 0x0000000,
    /// If set only from normal hit (only damage spells)
    PROC_EX_NORMAL_HIT          = 0x0000001,
    PROC_EX_CRITICAL_HIT        = 0x0000002,
    PROC_EX_MISS                = 0x0000004,
    PROC_EX_RESIST              = 0x0000008,
    PROC_EX_DODGE               = 0x0000010,
    PROC_EX_PARRY               = 0x0000020,
    PROC_EX_BLOCK               = 0x0000040,
    PROC_EX_EVADE               = 0x0000080,
    PROC_EX_IMMUNE              = 0x0000100,
    PROC_EX_DEFLECT             = 0x0000200,
    PROC_EX_ABSORB              = 0x0000400,
    PROC_EX_REFLECT             = 0x0000800,
    /// The hit's interrupt effect (SPELL_EFFECT_INTERRUPT_CAST) stopped a spell its target was casting or channelling
    PROC_EX_INTERRUPT           = 0x0001000,
    PROC_EX_FULL_BLOCK          = 0x0002000,                // block al attack damage
    /// A row with this bit accepts only a hit (normal or critical) the row asks for, whether it dealt damage or not, a
    /// fully absorbed one included; every other kind of event is refused, even one the row names.
    PROC_EX_HIT_WITHOUT_DAMAGE  = 0x0004000,
    PROC_EX_RESERVED3           = 0x0008000,
    /// If set trigger always ( no matter another flags) used for drop charges
    PROC_EX_EX_TRIGGER_ALWAYS   = 0x0010000,
    /// If set trigger always but only one time (not used)
    PROC_EX_EX_ONE_TIME_TRIGGER = 0x0020000,
    /// For periodic heal
    PROC_EX_PERIODIC_POSITIVE   = 0x0040000,
    PROC_EX_CAST_END            = 0x0080000                 // procs on end of cast
};

struct SpellProcEventEntry
{
    uint32      schoolMask;                                 // if nonzero - bit mask for matching proc condition based on spell candidate's school: Fire=2, Mask=1<<(2-1)=2
    uint32      spellFamilyName;                            // if nonzero - for matching proc condition based on candidate spell's SpellFamilyNamer value
    ClassFamilyMask spellFamilyMask[MAX_EFFECT_INDEX];      // if nonzero - for matching proc condition based on candidate spell's SpellFamilyFlags  (like auras 107 and 108 do)
    uint32      procFlags;                                  // bitmask for matching proc event
    uint32      procEx;                                     // proc Extend info (see ProcFlagsEx)
    float       ppmRate;                                    // for melee (ranged?) damage spells - proc rate per minute. if zero, falls back to flat chance from Spell.dbc
    float       customChance;                               // Owerride chance (in most cases for debug only)
    uint32      cooldown;                                   // hidden cooldown in MILLISECONDS (world timer, SpellCooldownMgr proc store) used for some spell proc events, applied to _triggered_spell_
};

struct SpellBonusEntry
{
    float  direct_damage;
    float  dot_damage;
    float  ap_bonus;
    float  ap_dot_bonus;
};

typedef std::unordered_map<uint32, SpellProcEventEntry> SpellProcEventMap;
typedef std::unordered_map<uint32, SpellBonusEntry>     SpellBonusMap;

#define ELIXIR_BATTLE_MASK    0x01
#define ELIXIR_GUARDIAN_MASK  0x02
#define ELIXIR_FLASK_MASK     (ELIXIR_BATTLE_MASK|ELIXIR_GUARDIAN_MASK)
#define ELIXIR_UNSTABLE_MASK  0x04
#define ELIXIR_SHATTRATH_MASK 0x08
#define ELIXIR_WELL_FED       0x10                          // Some foods have SPELLFAMILY_POTION

struct SpellThreatEntry
{
    uint16 threat;
    float multiplier;
    float ap_bonus;
};

typedef std::map<uint32, uint8> SpellElixirMap;
typedef std::map<uint32, float> SpellProcItemEnchantMap;
typedef std::map<uint32, SpellThreatEntry> SpellThreatMap;

// Spell script target related declarations (accessed using SpellMgr functions)
enum SpellTargetType
{
    SPELL_TARGET_TYPE_GAMEOBJECT = 0,
    SPELL_TARGET_TYPE_CREATURE   = 1,
    SPELL_TARGET_TYPE_DEAD       = 2
};

#define MAX_SPELL_TARGET_TYPE 3

// coordinates for spells (accessed using SpellMgr functions)
struct SpellTargetPosition
{
    uint32 target_mapId;
    float  target_X;
    float  target_Y;
    float  target_Z;
    float  target_Orientation;
};

typedef std::unordered_map<uint32, SpellTargetPosition> SpellTargetPositionMap;

// Spell pet auras
class PetAura
{
    public:
        PetAura() :
            removeOnChangePet(false),
            damage(0)
        {
        }

        PetAura(uint32 petEntry, uint32 aura, bool _removeOnChangePet, int _damage) :
            removeOnChangePet(_removeOnChangePet), damage(_damage)
        {
            auras[petEntry] = aura;
        }

        uint32 GetAura(uint32 petEntry) const
        {
            std::map<uint32, uint32>::const_iterator itr = auras.find(petEntry);
            if (itr != auras.end())
            {
                return itr->second;
            }
            else
            {
                std::map<uint32, uint32>::const_iterator itr2 = auras.find(0);
                if (itr2 != auras.end())
                {
                    return itr2->second;
                }
                else
                {
                    return 0;
                }
            }
        }

        void AddAura(uint32 petEntry, uint32 aura)
        {
            auras[petEntry] = aura;
        }

        bool IsRemovedOnChangePet() const
        {
            return removeOnChangePet;
        }

        int32 GetDamage() const
        {
            return damage;
        }

    private:
        std::map<uint32, uint32> auras;
        bool removeOnChangePet;
        int32 damage;
};
typedef std::map<uint32, PetAura> SpellPetAuraMap;

/// Whether the player a spell area is checked for meets the condition `conditionId`. The caller,
/// which knows the player and may read the conditions, answers.
typedef std::function<bool(uint32 conditionId)> SpellAreaConditionCheck;

struct SpellArea
{
    uint32 spellId;
    uint32 areaId;                                          // zone/subzone/or 0 is not limited to zone
    uint32 questStart;                                      // quest start (quest must be active or rewarded for spell apply)
    uint32 questEnd;                                        // quest end (quest don't must be rewarded for spell apply)
    uint16 conditionId;                                     // conditionId - will replace questStart, questEnd, raceMask, gender and questStartCanActive
    int32  auraSpell;                                       // spell aura must be applied for spell apply )if possitive) and it don't must be applied in other case
    uint32 raceMask;                                        // can be applied only to races
    Gender gender;                                          // can be applied only to gender
    bool questStartCanActive;                               // if true then quest start can be active (not only rewarded)
    bool autocast;                                          // if true then auto applied at area enter, in other case just allowed to cast
};

typedef std::multimap < uint32 /*applySpellId*/, SpellArea > SpellAreaMap;
typedef std::multimap < uint32 /*auraSpellId*/, SpellArea const* > SpellAreaForAuraMap;
typedef std::multimap < uint32 /*areaOrZoneId*/, SpellArea const* > SpellAreaForAreaMap;
typedef std::pair<SpellAreaMap::const_iterator, SpellAreaMap::const_iterator> SpellAreaMapBounds;
typedef std::pair<SpellAreaForAuraMap::const_iterator, SpellAreaForAuraMap::const_iterator>  SpellAreaForAuraMapBounds;
typedef std::pair<SpellAreaForAreaMap::const_iterator, SpellAreaForAreaMap::const_iterator>  SpellAreaForAreaMapBounds;


// Spell rank chain  (accessed using SpellMgr functions)
struct SpellChainNode
{
    uint32 prev;
    uint32 first;
    uint32 req;
    uint8  rank;
};

typedef std::unordered_map<uint32, SpellChainNode> SpellChainMap;
typedef std::multimap<uint32, uint32> SpellChainMapNext;

// Spell learning properties (accessed using SpellMgr functions)
struct SpellLearnSkillNode
{
    uint16 skill;
    uint16 step;
    uint16 value;                                           // 0  - max skill value for player level
    uint16 maxvalue;                                        // 0  - max skill value for player level
};

typedef std::map<uint32, SpellLearnSkillNode> SpellLearnSkillMap;

struct SpellLearnSpellNode
{
    uint32 spell;
    bool active;                                            // show in spellbook or not
    bool autoLearned;
};

typedef std::multimap<uint32, SpellLearnSpellNode> SpellLearnSpellMap;
typedef std::pair<SpellLearnSpellMap::const_iterator, SpellLearnSpellMap::const_iterator> SpellLearnSpellMapBounds;

typedef std::multimap<uint32, SkillLineAbilityEntry const*> SkillLineAbilityMap;
typedef std::pair<SkillLineAbilityMap::const_iterator, SkillLineAbilityMap::const_iterator> SkillLineAbilityMapBounds;

typedef std::multimap<uint32, SkillRaceClassInfoEntry const*> SkillRaceClassInfoMap;
typedef std::pair<SkillRaceClassInfoMap::const_iterator, SkillRaceClassInfoMap::const_iterator> SkillRaceClassInfoMapBounds;

typedef std::multimap<uint32, uint32> PetLevelupSpellSet;
typedef std::map<uint32, PetLevelupSpellSet> PetLevelupSpellMap;

struct PetDefaultSpellsEntry
{
    PetDefaultSpellsEntry()
    {
        memset(&spellid, 0, sizeof(spellid));
    }

    uint32 spellid[MAX_CREATURE_SPELL_DATA_SLOT];
};

// < 0 for petspelldata id, > 0 for creature_id
typedef std::map<int32, PetDefaultSpellsEntry> PetDefaultSpellsMap;

/**
 * Checks whether the specified skill is a primary profession.
 */
bool IsPrimaryProfessionSkill(uint32 skill);

inline bool IsProfessionSkill(uint32 skill)
{
    return  IsPrimaryProfessionSkill(skill) || skill == SKILL_FISHING || skill == SKILL_COOKING || skill == SKILL_FIRST_AID;
}

inline bool IsProfessionOrRidingSkill(uint32 skill)
{
    return  IsProfessionSkill(skill) || skill == SKILL_RIDING;
}

class SpellMgr
{
        friend struct DoSpellBonuses;
        friend struct DoSpellProcEvent;
        friend struct DoSpellProcItemEnchant;

        // Constructors
    public:
        SpellMgr();
        ~SpellMgr();

        // Accessors (const or static functions)
    public:

        SpellElixirMap const& GetSpellElixirMap() const { return mSpellElixirs; }

        uint32 GetSpellElixirMask(uint32 spellid) const
        {
            SpellElixirMap::const_iterator itr = mSpellElixirs.find(spellid);
            if (itr == mSpellElixirs.end())
            {
                return 0x0;
            }

            return itr->second;
        }

        SpellSpecific GetSpellElixirSpecific(uint32 spellid) const
        {
            uint32 mask = GetSpellElixirMask(spellid);

            // flasks must have all bits set from ELIXIR_FLASK_MASK
            if ((mask & ELIXIR_FLASK_MASK) == ELIXIR_FLASK_MASK)
            {
                return SPELL_FLASK_ELIXIR;
            }
            else if (mask & ELIXIR_BATTLE_MASK)
            {
                return SPELL_BATTLE_ELIXIR;
            }
            else if (mask & ELIXIR_GUARDIAN_MASK)
            {
                return SPELL_GUARDIAN_ELIXIR;
            }
            else if (mask & ELIXIR_WELL_FED)
            {
                return SPELL_WELL_FED;
            }
            else
            {
                return SPELL_NORMAL;
            }
        }

        SpellThreatEntry const* GetSpellThreatEntry(uint32 spellid) const
        {
            SpellThreatMap::const_iterator itr = mSpellThreatMap.find(spellid);
            if (itr != mSpellThreatMap.end())
            {
                return &itr->second;
            }

            return NULL;
        }

        float GetSpellThreatMultiplier(SpellEntry const* spellInfo) const
        {
            if (!spellInfo)
            {
                return 1.0f;
            }

            if (SpellThreatEntry const* entry = GetSpellThreatEntry(spellInfo->ID))
            {
                return entry->multiplier;
            }

            return 1.0f;
        }

        // Spell proc events
        SpellProcEventEntry const* GetSpellProcEvent(uint32 spellId) const
        {
            SpellProcEventMap::const_iterator itr = mSpellProcEventMap.find(spellId);
            if (itr != mSpellProcEventMap.end())
            {
                return &itr->second;
            }
            return NULL;
        }

        // Spell procs from item enchants
        float GetItemEnchantProcChance(uint32 spellid) const
        {
            SpellProcItemEnchantMap::const_iterator itr = mSpellProcItemEnchantMap.find(spellid);
            if (itr == mSpellProcItemEnchantMap.end())
            {
                return 0.0f;
            }

            return itr->second;
        }

        static bool IsSpellProcEventCanTriggeredBy(SpellProcEventEntry const* spellProcEvent, uint32 EventProcFlag, SpellEntry const* procSpell, uint32 procFlags, uint32 procExtra);

        /// Whether a proc effect without a class mask accepts the event: with no extra requirement, a normal or critical hit
        /// that dealt damage or healed, or a cast end; with one, any event except a hit or crit the row asks for that dealt
        /// no damage and healed nothing; with PROC_EX_HIT_WITHOUT_DAMAGE, only a hit or crit the row asks for, damage or not.
        static bool HitKindAccepted(uint32 eventProcEx, uint32 procEx, bool active);

        /// Whether a proc event's `procEx` says its hit interrupted a spell its target was casting or channelling: the
        /// hit's interrupt effect (Spell::EffectInterruptCast) stopped one, and the event carries PROC_EX_INTERRUPT.
        static bool InterruptedACast(uint32 procEx);

        // Spell bonus data
        SpellBonusEntry const* GetSpellBonusData(uint32 spellId) const
        {
            // Lookup data
            SpellBonusMap::const_iterator itr = mSpellBonusMap.find(spellId);
            if (itr != mSpellBonusMap.end())
            {
                return &itr->second;
            }

            return NULL;
        }

        // Spell target coordinates
        SpellTargetPosition const* GetSpellTargetPosition(uint32 spell_id) const
        {
            SpellTargetPositionMap::const_iterator itr = mSpellTargetPositions.find(spell_id);
            if (itr != mSpellTargetPositions.end())
            {
                return &itr->second;
            }
            return NULL;
        }

        // Spell ranks chains
        SpellChainNode const* GetSpellChainNode(uint32 spell_id) const
        {
            SpellChainMap::const_iterator itr = mSpellChains.find(spell_id);
            if (itr == mSpellChains.end())
            {
                return NULL;
            }

            return &itr->second;
        }

        uint32 GetFirstSpellInChain(uint32 spell_id) const
        {
            if (SpellChainNode const* node = GetSpellChainNode(spell_id))
            {
                return node->first;
            }

            return spell_id;
        }

        uint32 GetPrevSpellInChain(uint32 spell_id) const
        {
            if (SpellChainNode const* node = GetSpellChainNode(spell_id))
            {
                return node->prev;
            }

            return 0;
        }

        SpellChainMapNext const& GetSpellChainNext() const { return mSpellChainsNext; }

        template<typename Worker>
        void doForHighRanks(uint32 spellid, Worker& worker)
        {
            SpellChainMapNext const& nextMap = GetSpellChainNext();
            for (SpellChainMapNext::const_iterator itr = nextMap.lower_bound(spellid); itr != nextMap.upper_bound(spellid); ++itr)
            {
                worker(itr->second);
                doForHighRanks(itr->second, worker);
            }
        }

        // Note: not use rank for compare to spell ranks: spell chains isn't linear order
        // Use IsHighRankOfSpell instead
        uint8 GetSpellRank(uint32 spell_id) const
        {
            if (SpellChainNode const* node = GetSpellChainNode(spell_id))
            {
                return node->rank;
            }

            return 0;
        }

        bool IsHighRankOfSpell(uint32 spell1, uint32 spell2) const
        {
            SpellChainMap::const_iterator itr = mSpellChains.find(spell1);

            uint32 rank2 = GetSpellRank(spell2);

            // not ordered correctly by rank value
            if (itr == mSpellChains.end() || !rank2 || itr->second.rank <= rank2)
            {
                return false;
            }

            // check present in same rank chain
            for (; itr != mSpellChains.end(); itr = mSpellChains.find(itr->second.prev))
                if (itr->second.prev == spell2)
                {
                    return true;
                }

            return false;
        }

        bool IsRankSpellDueToSpell(SpellEntry const* spellInfo_1, uint32 spellId_2) const;
        bool IsNoStackSpellDueToSpell(uint32 spellId_1, uint32 spellId_2) const;
        bool canStackSpellRanksInSpellBook(SpellEntry const* spellInfo) const;
        bool IsRankedSpellNonStackableInSpellBook(SpellEntry const* spellInfo) const
        {
            return !canStackSpellRanksInSpellBook(spellInfo) && GetSpellRank(spellInfo->ID) != 0;
        }

        // return true if spell1 can affect spell2
        bool IsSpellCanAffectSpell(SpellEntry const* spellInfo_1, SpellEntry const* spellInfo_2) const;

        SpellEntry const* SelectAuraRankForLevel(SpellEntry const* spellInfo, uint32 Level) const;

        // Spell learning
        SpellLearnSkillNode const* GetSpellLearnSkill(uint32 spell_id) const
        {
            SpellLearnSkillMap::const_iterator itr = mSpellLearnSkills.find(spell_id);
            if (itr != mSpellLearnSkills.end())
            {
                return &itr->second;
            }
            else
            {
                return NULL;
            }
        }

        bool IsSpellLearnSpell(uint32 spell_id) const
        {
            return mSpellLearnSpells.find(spell_id) != mSpellLearnSpells.end();
        }

        SpellLearnSpellMapBounds GetSpellLearnSpellMapBounds(uint32 spell_id) const
        {
            return mSpellLearnSpells.equal_range(spell_id);
        }

        bool IsSpellLearnToSpell(uint32 spell_id1, uint32 spell_id2) const
        {
            SpellLearnSpellMapBounds bounds = GetSpellLearnSpellMapBounds(spell_id1);
            for (SpellLearnSpellMap::const_iterator i = bounds.first; i != bounds.second; ++i)
                if (i->second.spell == spell_id2)
                {
                    return true;
                }
            return false;
        }

        static bool IsProfessionOrRidingSpell(uint32 spellId);
        static bool IsProfessionSpell(uint32 spellId);
        static bool IsPrimaryProfessionSpell(uint32 spellId);
        bool IsPrimaryProfessionFirstRankSpell(uint32 spellId) const;
        uint32 GetProfessionSpellMinLevel(uint32 spellId);

        bool IsSkillBonusSpell(uint32 spellId) const;

        /// Whether the client can use the spell: its created items, its reagents and the spells it
        /// teaches exist. Each problem found goes into `problems` when given, in the order found,
        /// and otherwise to the DB error log when `logProblems` is set.
        static bool IsSpellValid(SpellEntry const* spellInfo, std::vector<std::string>* problems = NULL, bool logProblems = true);

        SkillLineAbilityMapBounds GetSkillLineAbilityMapBounds(uint32 spell_id) const
        {
            return mSkillLineAbilityMap.equal_range(spell_id);
        }

        SkillRaceClassInfoMapBounds GetSkillRaceClassInfoMapBounds(uint32 skill_id) const
        {
            return mSkillRaceClassInfoMap.equal_range(skill_id);
        }

        PetAura const* GetPetAura(uint32 spell_id, SpellEffectIndex eff)
        {
            SpellPetAuraMap::const_iterator itr = mSpellPetAuraMap.find((spell_id << 8) + eff);
            if (itr != mSpellPetAuraMap.end())
            {
                return &itr->second;
            }
            else
            {
                return NULL;
            }
        }

        PetLevelupSpellSet const* GetPetLevelupSpellList(uint32 petFamily) const
        {
            PetLevelupSpellMap::const_iterator itr = mPetLevelupSpellMap.find(petFamily);
            if (itr != mPetLevelupSpellMap.end())
            {
                return &itr->second;
            }
            else
            {
                return NULL;
            }
        }

        // < 0 for petspelldata id, > 0 for creature_id
        PetDefaultSpellsEntry const* GetPetDefaultSpellsEntry(int32 id) const
        {
            PetDefaultSpellsMap::const_iterator itr = mPetDefaultSpellsMap.find(id);
            if (itr != mPetDefaultSpellsMap.end())
            {
                return &itr->second;
            }
            return NULL;
        }

        SpellAreaMapBounds GetSpellAreaMapBounds(uint32 spell_id) const
        {
            return mSpellAreaMap.equal_range(spell_id);
        }

        SpellAreaForAuraMapBounds GetSpellAreaForAuraMapBounds(uint32 spell_id) const
        {
            return mSpellAreaForAuraMap.equal_range(spell_id);
        }

        SpellAreaForAreaMapBounds GetSpellAreaForAreaMapBounds(uint32 area_id) const
        {
            return mSpellAreaForAreaMap.equal_range(area_id);
        }

        // Modifiers
    public:
        static SpellMgr& Instance();

        void CheckUsedSpells(char const* table);

        /// The script targets of `spellId`, in the order loaded.
        SpellScriptTargetStore::Bounds GetSpellScriptTargets(uint32 spellId) const
        {
            return mSpellScriptTargets.GetBounds(spellId);
        }

        /// The spells a class learns with its skill line at a level.
        SkillLevelSpellStore const& GetSkillLevelSpells() const
        {
            return mSkillLevelSpells;
        }

        // Loading data at server startup
        void LoadSpellChains();
        void LoadSpellLearnSkills();
        void LoadSpellLearnSpells();
        void LoadSpellScriptTarget();
        /// Reloads the spell script targets; when the table cannot be read, keeps the targets already loaded. Answers how the read ended.
        TableReadStatus ReloadSpellScriptTarget();
        void LoadSpellElixirs();
        void LoadSpellProcEvents();
        void LoadSpellProcItemEnchant();
        void LoadSpellBonuses();
        void LoadSpellTargetPositions();
        void LoadSpellThreats();
        void LoadSkillLineAbilityMap();
        void LoadSkillRaceClassInfoMap();
        void LoadSkillLevelSpells();
        void LoadSpellPetAuras();
        void LoadPetLevelupSpellMap();
        void LoadPetDefaultSpells();
        void LoadSpellAreas();

    private:
        bool LoadPetDefaultSpells_helper(CreatureInfo const* cInfo, PetDefaultSpellsEntry& petDefSpells);

        SpellChainMap      mSpellChains;
        SpellChainMapNext  mSpellChainsNext;
        SpellLearnSkillMap mSpellLearnSkills;
        SpellLearnSpellMap mSpellLearnSpells;
        SpellTargetPositionMap mSpellTargetPositions;
        SpellElixirMap     mSpellElixirs;
        SpellThreatMap     mSpellThreatMap;
        SpellProcEventMap  mSpellProcEventMap;
        SpellProcItemEnchantMap mSpellProcItemEnchantMap;
        SpellBonusMap      mSpellBonusMap;
        SkillLineAbilityMap mSkillLineAbilityMap;
        SkillRaceClassInfoMap mSkillRaceClassInfoMap;
        SpellPetAuraMap     mSpellPetAuraMap;
        PetLevelupSpellMap  mPetLevelupSpellMap;
        PetDefaultSpellsMap mPetDefaultSpellsMap;           // only spells not listed in related mPetLevelupSpellMap entry
        SpellAreaMap         mSpellAreaMap;
        SpellAreaForAuraMap  mSpellAreaForAuraMap;
        SpellAreaForAreaMap  mSpellAreaForAreaMap;
        SpellScriptTargetStore mSpellScriptTargets;
        SkillLevelSpellStore mSkillLevelSpells;
};

#define sSpellMgr SpellMgr::Instance()
#endif
