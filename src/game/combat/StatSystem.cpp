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

#include <cmath>
#include "Utilities/Errors.h"
#include <algorithm>
#include <iterator>
#include <map>
#include <utility>
#include <vector>
#include "data/dbc/DBCStores.h"
#include "combat/CreatureMana.h"
#include "entities/unit/Unit.h"
#include "combat/PetOwnerShare.h"
#include "combat/SpellBonus.h"
#include "combat/WeaponDamage.h"
#include "entities/player/Player.h"
#include "entities/player/inventory/InventoryMgr.h"
#include "entities/creature/Pet.h"
#include "entities/creature/Creature.h"
#include "entities/item/Item.h"
#include "data/dbc/SharedDefines.h"
#include "spells/hooks/AttackPowerHook.h"
#include "spells/hooks/AuraAmountHook.h"
#include "spells/auras/SpellAuras.h"
#include "spells/data/SpellMgr.h"
#include "spells/data/tables/StackingTables.h"
#include "spells/data/tables/SummonPetTables.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "entities/player/talents/TalentMgr.h"
#include "data/records/CreatureRecords.h"
#include "entities/unit/UnitAuras.h"
#include "entities/unit/UnitCombat.h"

/*#######################################
########                         ########
########   PLAYERS STAT SYSTEM   ########
########                         ########
#######################################*/

/**
 * @brief Recalculates one player stat and dependent values.
 *
 * @param stat The stat to update.
 * @return true if the stat was updated; otherwise, false.
 */
bool Player::UpdateStats(Stats stat)
{
    if (stat > STAT_SPIRIT)
    {
        return false;
    }

    // value = ((base_value * base_pct) + total_value) * total_pct
    float value  = GetTotalStatValue(stat);

    SetStat(stat, int32(value));

    if (stat == STAT_STAMINA || stat == STAT_INTELLECT)
    {
        Pet* pet = GetPet();
        if (pet)
        {
            pet->UpdateStats(stat);
        }
    }

    switch (stat)
    {
        case STAT_STRENGTH:
            break;
        case STAT_AGILITY:
            UpdateArmor();
            UpdateAllCritPercentages();
            UpdateDodgePercentage();
            break;
        case STAT_STAMINA:   UpdateMaxHealth(); break;
        case STAT_INTELLECT:
            UpdateMaxPower(POWER_MANA);
            UpdateAllSpellCritChances();
            UpdateArmor();                                  // SPELL_AURA_MOD_RESISTANCE_OF_INTELLECT_PERCENT, only armor currently
            break;

        case STAT_SPIRIT:
            break;

        default:
            break;
    }
    // Need update (exist AP from stat auras)
    UpdateAttackPowerAndDamage();
    UpdateAttackPowerAndDamage(true);

    UpdateSpellDamageAndHealingBonus();
    UpdateManaRegen();

    // Update ratings in exist SPELL_AURA_MOD_RATING_FROM_STAT and only depends from stat
    uint32 mask = 0;
    UnitAuras::AuraList const& modRatingFromStat = Auras().GetAurasByType(SPELL_AURA_MOD_RATING_FROM_STAT);
    for (UnitAuras::AuraList::const_iterator i = modRatingFromStat.begin(); i != modRatingFromStat.end(); ++i)
        if (Stats((*i)->GetMiscBValue()) == stat)
        {
            mask |= (*i)->GetMiscValue();
        }
    if (mask)
    {
        for (uint32 rating = 0; rating < MAX_COMBAT_RATING; ++rating)
            if (mask & (1 << rating))
            {
                ApplyRatingMod(CombatRating(rating), 0, true);
            }
    }
    return true;
}

void Player::ApplySpellPowerBonus(int32 amount, bool apply)
{
    m_baseSpellPower += apply ? amount : -amount;

    // For speed just update for client
    ApplyModUInt32Value(PLAYER_FIELD_MOD_HEALING_DONE_POS, amount, apply);
    for (int i = SPELL_SCHOOL_HOLY; i < MAX_SPELL_SCHOOL; ++i)
    {
        ApplyModUInt32Value(PLAYER_FIELD_MOD_DAMAGE_DONE_POS + i, amount, apply);;
    }
}

/**
 * @brief Updates player spell damage and healing bonus fields.
 */
void Player::UpdateSpellDamageAndHealingBonus()
{
    // Magic damage modifiers implemented in UnitCombat::SpellDamageBonusDone
    // This information for client side use only
    // Get healing bonus for all schools
    SetStatInt32Value(PLAYER_FIELD_MOD_HEALING_DONE_POS, Combat().SpellBaseHealingBonusDone(SPELL_SCHOOL_MASK_ALL));
    // Get damage bonus for all schools
    for (int i = SPELL_SCHOOL_HOLY; i < MAX_SPELL_SCHOOL; ++i)
    {
        SetStatInt32Value(PLAYER_FIELD_MOD_DAMAGE_DONE_POS + i, Combat().SpellBaseDamageBonusDone(SpellSchoolMask(1 << i)));
    }

    SetStatFloatValue(PLAYER_FIELD_OVERRIDE_SPELL_POWER_BY_AP_PCT, Auras().GetTotalAuraModifier(SPELL_AURA_OVERRIDE_SPELL_POWER_BY_AP_PCT));
}

/**
 * @brief Recalculates all player stats and derived combat values.
 *
 * @return true.
 */
bool Player::UpdateAllStats()
{
    for (int i = STAT_STRENGTH; i < MAX_STATS; ++i)
    {
        float value = GetTotalStatValue(Stats(i));
        SetStat(Stats(i), (int32)value);
    }

    UpdateArmor();
    // calls UpdateAttackPowerAndDamage() in UpdateArmor for SPELL_AURA_MOD_ATTACK_POWER_OF_ARMOR
    UpdateAttackPowerAndDamage(true);
    UpdateMaxHealth();

    for (uint32 i = POWER_MANA; i < MAX_POWERS; ++i)
    {
        UpdateMaxPower(Powers(i));
    }

    UpdateAllRatings();
    UpdateAllCritPercentages();
    UpdateAllSpellCritChances();
    UpdateBlockPercentage();
    UpdateParryPercentage();
    UpdateShieldBlockDamageValue();
    UpdateDodgePercentage();
    UpdateArmorPenetration();
    UpdateSpellDamageAndHealingBonus();
    UpdateManaRegen();
    UpdateExpertise(BASE_ATTACK);
    UpdateExpertise(OFF_ATTACK);
    for (int i = SPELL_SCHOOL_NORMAL; i < MAX_SPELL_SCHOOL; ++i)
    {
        UpdateResistances(i);
    }

    return true;
}

/**
 * @brief Updates player resistances for one school.
 *
 * @param school The spell school to update.
 */
void Player::UpdateResistances(uint32 school)
{
    if (school > SPELL_SCHOOL_NORMAL)
    {
        float value  = GetTotalAuraModValue(UnitMods(UNIT_MOD_RESISTANCE_START + school));
        SetResistance(SpellSchools(school), int32(value));

        Pet* pet = GetPet();
        if (pet)
        {
            pet->UpdateResistances(school);
        }
    }
    else
    {
        UpdateArmor();
    }
}

/**
 * @brief Recalculates player armor.
 */
void Player::UpdateArmor()
{
    float value;
    UnitMods unitMod = UNIT_MOD_ARMOR;

    value  = GetModifierValue(unitMod, BASE_VALUE);         // base armor (from items)
    value *= GetModifierValue(unitMod, BASE_PCT);           // armor percent from items
    value += GetModifierValue(unitMod, TOTAL_VALUE);

    // add dynamic flat mods
    UnitAuras::AuraList const& mResbyIntellect = Auras().GetAurasByType(SPELL_AURA_MOD_RESISTANCE_OF_STAT_PERCENT);
    for (UnitAuras::AuraList::const_iterator i = mResbyIntellect.begin(); i != mResbyIntellect.end(); ++i)
    {
        Modifier* mod = (*i)->GetModifier();
        if (mod->m_miscvalue & SPELL_SCHOOL_MASK_NORMAL)
        {
            value += int32(GetStat(Stats((*i)->GetMiscBValue())) * mod->m_amount / 100.0f);
        }
    }

    value *= GetModifierValue(unitMod, TOTAL_PCT);

    SetArmor(int32(value));

    Pet* pet = GetPet();
    if (pet)
    {
        pet->UpdateArmor();
    }

    UpdateAttackPowerAndDamage();                           // armor dependent auras update for SPELL_AURA_MOD_ATTACK_POWER_OF_ARMOR
}

/**
 * @brief Computes bonus health gained from stamina.
 *
 * @return The health bonus from stamina.
 */
float Player::GetHealthBonusFromStamina()
{
    GtOCTHpPerStaminaEntry const* hpBase = sGtOCTHpPerStaminaStore.LookupEntry((getClass() - 1) * GT_MAX_LEVEL + getLevel() - 1);

    float stamina = GetStat(STAT_STAMINA);

    float baseStam = stamina < 20 ? stamina : 20;
    float moreStam = stamina - baseStam;
    if (moreStam < 0.0f)
    {
        moreStam = 0.0f;
    }

    return baseStam + moreStam * hpBase->ratio;
}

/**
 * @brief Computes bonus mana gained from intellect.
 *
 * @return The mana bonus from intellect.
 */
float Player::GetManaBonusFromIntellect()
{
    float intellect = GetStat(STAT_INTELLECT);

    float baseInt = intellect < 20 ? intellect : 20;
    float moreInt = intellect - baseInt;

    return baseInt + (moreInt * 15.0f);
}

/**
 * @brief Recalculates player maximum health.
 */
void Player::UpdateMaxHealth()
{
    UnitMods unitMod = UNIT_MOD_HEALTH;

    float value = GetModifierValue(unitMod, BASE_VALUE) + GetCreateHealth();
    value *= GetModifierValue(unitMod, BASE_PCT);
    value += GetModifierValue(unitMod, TOTAL_VALUE) + GetHealthBonusFromStamina();
    value *= GetModifierValue(unitMod, TOTAL_PCT);

    SetMaxHealth((uint32)value);
}

/**
 * @brief Recalculates player maximum power for one resource type.
 *
 * @param power The power type to update.
 */
void Player::UpdateMaxPower(Powers power)
{
    MANGOS_ASSERT(power < MAX_POWERS);

    UnitMods unitMod = UnitMods(UNIT_MOD_POWER_START + power);

    uint32 create_power = GetCreateMaxPowers(power);

    // ignore classes without mana
    float bonusPower = (power == POWER_MANA && create_power > 0) ? GetManaBonusFromIntellect() : 0;

    float value = GetModifierValue(unitMod, BASE_VALUE) + create_power;
    value *= GetModifierValue(unitMod, BASE_PCT);
    value += GetModifierValue(unitMod, TOTAL_VALUE) +  bonusPower;
    value *= GetModifierValue(unitMod, TOTAL_PCT);

    SetMaxPower(power, uint32(value));
}

/**
 * @brief Recalculates player attack power and derived damage.
 *
 * @param ranged true to update ranged attack power; otherwise, melee.
 */
void Player::UpdateAttackPowerAndDamage(bool ranged)
{
    ChrClassesEntry const * chrEntry = sChrClassesStore.LookupEntry(getClass());
    MANGOS_ASSERT(chrEntry);

    float val2 = 0.0f;
    float level = float(getLevel());

    UnitMods unitMod = ranged ? UNIT_MOD_ATTACK_POWER_RANGED : UNIT_MOD_ATTACK_POWER;

    uint16 index = UNIT_FIELD_ATTACK_POWER;
    uint16 index_mod = UNIT_FIELD_ATTACK_POWER_MOD_POS;
    uint16 index_mult = UNIT_FIELD_ATTACK_POWER_MULTIPLIER;

    if (ranged)
    {
        index = UNIT_FIELD_RANGED_ATTACK_POWER;
        index_mod = UNIT_FIELD_RANGED_ATTACK_POWER_MOD_POS;
        index_mult = UNIT_FIELD_RANGED_ATTACK_POWER_MULTIPLIER;

        float rapPerAgi = std::max(GetStat(STAT_AGILITY) - 10.0f, 0.0f) * chrEntry->RangedAttackPowerPerAgility;

        switch (getClass())
        {
            case CLASS_HUNTER: val2 =  level * 2.0f + rapPerAgi;    break;
            case CLASS_ROGUE:  val2 =  level        + rapPerAgi;    break;
            case CLASS_WARRIOR: val2 = level        + rapPerAgi;    break;
            default: break;
        }
    }
    else
    {
        float apPerAgi = std::max(GetStat(STAT_AGILITY) - 10.0f, 0.0f) * chrEntry->AttackPowerPerAgility;
        float apPerStr = std::max(GetStat(STAT_STRENGTH) - 10.0f, 0.0f) * chrEntry->AttackPowerPerStrength;
        float levelmod;
        switch (getClass())
        {
            case CLASS_WARRIOR:
            case CLASS_PALADIN:
            case CLASS_DEATH_KNIGHT:
            case CLASS_DRUID:
                levelmod = 3.0f;
                break;
            default:
                levelmod = 2.0f;
                break;
        }

        val2 = level * levelmod + apPerAgi + apPerStr;

        // A feral form (form flag 0x20) gives a druid 2 attack power for each Agility above 10. The client's tooltip
        // function multiplies his Agility by the class's attack power per Strength, so it reads 1 since patch 4.2.0
        // halved that number; the patch left the Agility of Cat and Bear Form at 2.
        if (getClass() == CLASS_DRUID && GetShapeshiftForm())
        {
            if (SpellShapeshiftFormEntry const * entry = sSpellShapeshiftFormStore.LookupEntry(uint32(GetShapeshiftForm())))
                if (entry->Flags & 0x20)
                {
                    float const feralAttackPowerPerAgility = 2.0f;
                    val2 += std::max(GetStat(STAT_AGILITY) - 10.0f, 0.0f) * chrEntry->AttackPowerPerStrength *
                            feralAttackPowerPerAgility;
                }
        }
    }

    SetModifierValue(unitMod, BASE_VALUE, val2);

    float base_attPower  = GetModifierValue(unitMod, BASE_VALUE) * GetModifierValue(unitMod, BASE_PCT);
    float attPowerMod = GetModifierValue(unitMod, TOTAL_VALUE);

    // add dynamic flat mods
    if (!ranged)
    {
        UnitAuras::AuraList const& mAPbyArmor = Auras().GetAurasByType(SPELL_AURA_MOD_ATTACK_POWER_OF_ARMOR);
        for (UnitAuras::AuraList::const_iterator iter = mAPbyArmor.begin(); iter != mAPbyArmor.end(); ++iter)
            // always: ((*i)->GetModifier()->m_miscvalue == 1 == SPELL_SCHOOL_MASK_NORMAL)
            attPowerMod += int32(GetArmor() / (*iter)->GetModifier()->m_amount);
    }

    // what the script of his shapeshift spell multiplies his whole melee attack power by
    float formFactor = 1.0f;
    if (!ranged)
    {
        UnitAuras::AuraList const& forms = Auras().GetAurasByType(SPELL_AURA_MOD_SHAPESHIFT);
        if (!forms.empty())
        {
            AttackPowerContext context(*this, formFactor);
            SpellHandlerRegistry::Game().Dispatch<AttackPowerHook>(forms.front()->GetId(), context);
        }
    }

    float attPowerMultiplier = GetModifierValue(unitMod, TOTAL_PCT) * formFactor - 1.0f;

    SetInt32Value(index, (uint32)base_attPower);            // UNIT_FIELD_(RANGED)_ATTACK_POWER field
    SetInt32Value(index_mod, (uint32)attPowerMod);          // UNIT_FIELD_(RANGED)_ATTACK_POWER_MODS field
    SetFloatValue(index_mult, attPowerMultiplier);          // UNIT_FIELD_(RANGED)_ATTACK_POWER_MULTIPLIER field

    // automatically update weapon damage after attack power modification
    if (ranged)
    {
        UpdateDamagePhysical(RANGED_ATTACK);

        Pet* pet = GetPet();                                // update pet's AP
        if (pet)
        {
            pet->UpdateAttackPowerAndDamage();
        }
    }
    else
    {
        UpdateDamagePhysical(BASE_ATTACK);
        if (CanDualWield() && Combat().haveOffhandWeapon())          // allow update offhand damage only if player knows DualWield Spec and has equipped offhand weapon
        {
            UpdateDamagePhysical(OFF_ATTACK);
        }
    }
}

void Player::UpdateShieldBlockDamageValue()
{
    SetUInt32Value(PLAYER_SHIELD_BLOCK, GetShieldBlockDamageValue());
}

/**
 * @brief Calculates the player's minimum and maximum weapon damage.
 *
 * @param attType The attack type to evaluate.
 * @param normalized true to use normalized attack speed.
 * @param min_damage Receives the minimum damage value.
 * @param max_damage Receives the maximum damage value.
 */
void Player::CalculateMinMaxDamage(WeaponAttackType attType, bool normalized, float& min_damage, float& max_damage)
{
    UnitMods unitMod;

    switch (attType)
    {
        case BASE_ATTACK:
        default:
            unitMod = UNIT_MOD_DAMAGE_MAINHAND;
            break;
        case OFF_ATTACK:
            unitMod = UNIT_MOD_DAMAGE_OFFHAND;
            break;
        case RANGED_ATTACK:
            unitMod = UNIT_MOD_DAMAGE_RANGED;
            break;
    }

    float const att_speed = Combat().GetAPMultiplier(attType, normalized);
    float const modifierBaseValue = GetModifierValue(unitMod, BASE_VALUE);
    float const modifierBasePct = GetModifierValue(unitMod, BASE_PCT);
    float const modifierTotalValue = GetModifierValue(unitMod, TOTAL_VALUE);
    float const modifierTotalPct = GetModifierValue(unitMod, TOTAL_PCT);
    float const totalAttackPower = GetTotalAttackPowerValue(attType);
    float const weaponMinDamage = GetWeaponDamageRange(attType, MINDAMAGE);
    float const weaponMaxDamage = GetWeaponDamageRange(attType, MAXDAMAGE);
    bool const isInFeralForm = IsInFeralForm();

    uint32 weaponDelay = 0;
    uint32 attackTime = 0;
    bool canUseEquippedWeapon = false;
    float ammoDPS = 0.0f;
    if (isInFeralForm)
    {
        attackTime = GetAttackTime(attType);
        // bare hands, and a broken weapon, swing at the base attack time
        Item const* weapon = GetWeaponForAttack(attType, true, false);
        weaponDelay = weapon && weapon->GetProto()->Delay ? weapon->GetProto()->Delay : BASE_ATTACK_TIME;
    }
    else
    {
        canUseEquippedWeapon = Combat().CanUseEquippedWeapon(attType);
        if (canUseEquippedWeapon && attType == RANGED_ATTACK)
        {
            ammoDPS = GetAmmoDPS();
        }
    }

    Combat::CalculateMinMaxDamage(attType, att_speed, modifierBaseValue, modifierBasePct,
                                  modifierTotalValue, modifierTotalPct, totalAttackPower,
                                  weaponMinDamage, weaponMaxDamage, isInFeralForm,
                                  weaponDelay, canUseEquippedWeapon, attackTime, ammoDPS,
                                  BASE_MINDAMAGE, BASE_MAXDAMAGE, min_damage, max_damage);
}

/**
 * @brief Updates the player's physical damage display for one attack type.
 *
 * @param attType The attack type to update.
 */
void Player::UpdateDamagePhysical(WeaponAttackType attType)
{
    float mindamage;
    float maxdamage;

    CalculateMinMaxDamage(attType, false, mindamage, maxdamage);

    switch (attType)
    {
        case BASE_ATTACK:
        default:
            SetStatFloatValue(UNIT_FIELD_MINDAMAGE, mindamage);
            SetStatFloatValue(UNIT_FIELD_MAXDAMAGE, maxdamage);
            break;
        case OFF_ATTACK:
            SetStatFloatValue(UNIT_FIELD_MINOFFHANDDAMAGE, mindamage);
            SetStatFloatValue(UNIT_FIELD_MAXOFFHANDDAMAGE, maxdamage);
            break;
        case RANGED_ATTACK:
            SetStatFloatValue(UNIT_FIELD_MINRANGEDDAMAGE, mindamage);
            SetStatFloatValue(UNIT_FIELD_MAXRANGEDDAMAGE, maxdamage);
            break;
    }
}

/**
 * @brief Recalculates player block chance.
 */
void Player::UpdateBlockPercentage()
{
    // No block
    float value = 0.0f;
    if (CanBlock())
    {
        // Base value
        value = 5.0f;
        // Increase from SPELL_AURA_MOD_BLOCK_CHANCE_PERCENT aura
        // (a mastery keeps its fraction: the aura's amount holds only the whole number)
        for (Aura const* aura : Auras().GetAurasByType(SPELL_AURA_MOD_BLOCK_CHANCE_PERCENT))
        {
            Modifier const* mod = aura->GetModifier();
            if (!mod->m_amount)
            {
                // a mastery of a tree that is not his primary one
                continue;
            }
            float const coefficient = MasteryCoefficient(aura->GetSpellProto(), aura->GetSpellEffect());
            value += coefficient ? Combat::MasteryAmount(coefficient, GetFloatValue(PLAYER_MASTERY))
                                 : float(mod->m_amount);
        }
        // Increase from rating (exists only on auras)
        value += GetRatingBonusValue(CR_BLOCK);
        value = value < 0.0f ? 0.0f : value;
    }
    SetStatFloatValue(PLAYER_BLOCK_PERCENTAGE, value);
}

/**
 * @brief Recalculates player crit chance for one attack type.
 *
 * @param attType The attack type to update.
 */
void Player::UpdateCritPercentage(WeaponAttackType attType)
{
    BaseModGroup modGroup;
    uint16 index;
    CombatRating cr;

    switch (attType)
    {
        case OFF_ATTACK:
            modGroup = OFFHAND_CRIT_PERCENTAGE;
            index = PLAYER_OFFHAND_CRIT_PERCENTAGE;
            cr = CR_CRIT_MELEE;
            break;
        case RANGED_ATTACK:
            modGroup = RANGED_CRIT_PERCENTAGE;
            index = PLAYER_RANGED_CRIT_PERCENTAGE;
            cr = CR_CRIT_RANGED;
            break;
        case BASE_ATTACK:
        default:
            modGroup = CRIT_PERCENTAGE;
            index = PLAYER_CRIT_PERCENTAGE;
            cr = CR_CRIT_MELEE;
            break;
    }

    float value = GetTotalPercentageModValue(modGroup) + GetRatingBonusValue(cr);
    // Modify crit from weapon skill and maximized defense skill of same level victim difference
    value += (int32(GetMaxSkillValueForLevel()) - int32(GetMaxSkillValueForLevel())) * 0.04f;
    value = value < 0.0f ? 0.0f : value;
    SetStatFloatValue(index, value);
}

/**
 * @brief Recalculates all player melee and ranged crit values.
 */
void Player::UpdateAllCritPercentages()
{
    float value = GetMeleeCritFromAgility();

    SetBaseModValue(CRIT_PERCENTAGE, PCT_MOD, value);
    SetBaseModValue(OFFHAND_CRIT_PERCENTAGE, PCT_MOD, value);
    SetBaseModValue(RANGED_CRIT_PERCENTAGE, PCT_MOD, value);

    UpdateCritPercentage(BASE_ATTACK);
    UpdateCritPercentage(OFF_ATTACK);
    UpdateCritPercentage(RANGED_ATTACK);
}

const float Player::m_diminishing_k[MAX_CLASSES] =
{
    0.9560f,  // Warrior
    0.9560f,  // Paladin
    0.9880f,  // Hunter
    0.9880f,  // Rogue
    0.9830f,  // Priest
    0.9560f,  // DK
    0.9880f,  // Shaman
    0.9830f,  // Mage
    0.9830f,  // Warlock
    0.0f,     // ??
    0.9720f   // Druid
};

/**
 * @brief Recalculates player parry chance.
 */
void Player::UpdateParryPercentage()
{
    const float parry_cap[MAX_CLASSES] =
    {
        65.631440f,   // Warrior
        65.631440f,   // Paladin
        145.560408f,  // Hunter
        145.560408f,  // Rogue
        0.0f,         // Priest
        65.631440f,   // DK
        145.560408f,  // Shaman
        0.0f,         // Mage
        0.0f,         // Warlock
        0.0f,         // ??
        0.0f          // Druid
    };

    // No parry
    float value = 0.0f;
    uint32 pclass = getClass() - 1;
    if (CanParry() && parry_cap[pclass] > 0.0f)
    {
        // Base parry
        float nondiminishing = 5.0f;
        float diminishing = 0.0f;
        GetParryFromStrength(diminishing, nondiminishing);
        // Parry from rating
        diminishing += GetRatingBonusValue(CR_PARRY);
        // Parry from SPELL_AURA_MOD_PARRY_PERCENT aura
        nondiminishing += Auras().GetTotalAuraModifier(SPELL_AURA_MOD_PARRY_PERCENT);
        // apply diminishing formula to diminishing parry chance
        value = nondiminishing + diminishing * parry_cap[pclass] /
                (diminishing + parry_cap[pclass] * m_diminishing_k[pclass]);
        value = value < 0.0f ? 0.0f : value;
    }
    SetStatFloatValue(PLAYER_PARRY_PERCENTAGE, value);
}

/**
 * @brief Recalculates player dodge chance.
 */
void Player::UpdateDodgePercentage()
{
    const float dodge_cap[MAX_CLASSES] =
    {
        65.631440f,   // Warrior
        65.631440f,   // Paladin
        145.560408f,  // Hunter
        145.560408f,  // Rogue
        150.375940f,  // Priest
        65.631440f,   // DK
        145.560408f,  // Shaman
        150.375940f,  // Mage
        150.375940f,  // Warlock
        0.0f,         // ??
        116.890707f   // Druid
    };

    float diminishing = 0.0f;
    float nondiminishing = 0.0f;
    // Dodge from agility
    GetDodgeFromAgility(diminishing, nondiminishing);
    // Dodge from SPELL_AURA_MOD_DODGE_PERCENT aura
    nondiminishing += Auras().GetTotalAuraModifier(SPELL_AURA_MOD_DODGE_PERCENT);
    // Dodge from rating
    diminishing += GetRatingBonusValue(CR_DODGE);
    // apply diminishing formula to diminishing dodge chance
    uint32 pclass = getClass() - 1;
    float value = nondiminishing + (diminishing * dodge_cap[pclass] /
                                    (diminishing + dodge_cap[pclass] * m_diminishing_k[pclass]));
    value = value < 0.0f ? 0.0f : value;
    SetStatFloatValue(PLAYER_DODGE_PERCENTAGE, value);
}

/**
 * @brief Recalculates spell crit chance for one school.
 *
 * @param school The spell school to update.
 */
void Player::UpdateSpellCritChance(uint32 school)
{
    // For normal school set zero crit chance
    if (school == SPELL_SCHOOL_NORMAL)
    {
        SetFloatValue(PLAYER_SPELL_CRIT_PERCENTAGE1, 0.0f);
        return;
    }
    // For others recalculate it from:
    float crit = 0.0f;
    // Crit from Intellect
    crit += GetSpellCritFromIntellect();
    // Increase crit from SPELL_AURA_MOD_SPELL_CRIT_CHANCE
    crit += Auras().GetTotalAuraModifier(SPELL_AURA_MOD_SPELL_CRIT_CHANCE);
    // Increase crit from SPELL_AURA_MOD_ALL_CRIT_CHANCE
    crit += Auras().GetTotalAuraModifier(SPELL_AURA_MOD_ALL_CRIT_CHANCE);
    // Increase crit by school from SPELL_AURA_MOD_SPELL_CRIT_CHANCE_SCHOOL
    crit += Auras().GetTotalAuraModifierByMiscMask(SPELL_AURA_MOD_SPELL_CRIT_CHANCE_SCHOOL, 1 << school);
    // Increase crit from spell crit ratings
    crit += GetRatingBonusValue(CR_CRIT_SPELL);

    // Store crit value
    SetFloatValue(PLAYER_SPELL_CRIT_PERCENTAGE1 + school, crit);
}

namespace
{
    /// The hit chance of the held auras that count with the weapon `player` holds for `attack`.
    int32 HitChanceFromAuras(Player const& player, WeaponAttackType attack, Item const* leaving)
    {
        int32 chance = 0;
        for (Aura const* aura : player.Auras().GetAurasByType(SPELL_AURA_MOD_HIT_CHANCE))
        {
            if (WeaponFitsAura(player, *aura->GetSpellProto(), attack, leaving))
            {
                chance += aura->GetModifier()->m_amount;
            }
        }
        return chance;
    }
}

void Player::UpdateMeleeHitChances(Item const* leaving)
{
    Combat().m_modMeleeHitChance = HitChanceFromAuras(*this, BASE_ATTACK, leaving);
    Combat().m_modMeleeHitChance +=  GetRatingBonusValue(CR_HIT_MELEE);
}

void Player::UpdateRangedHitChances(Item const* leaving)
{
    Combat().m_modRangedHitChance = HitChanceFromAuras(*this, RANGED_ATTACK, leaving);
    Combat().m_modRangedHitChance += GetRatingBonusValue(CR_HIT_RANGED);
}

void Player::UpdateSpellHitChances()
{
    Combat().m_modSpellHitChance = Auras().GetTotalAuraModifier(SPELL_AURA_MOD_SPELL_HIT_CHANCE);
    Combat().m_modSpellHitChance += GetRatingBonusValue(CR_HIT_SPELL);
}

/**
 * @brief Recalculates spell crit chance for all schools.
 */
void Player::UpdateAllSpellCritChances()
{
    for (int i = SPELL_SCHOOL_NORMAL; i < MAX_SPELL_SCHOOL; ++i)
    {
        UpdateSpellCritChance(i);
    }
}

void Player::UpdateExpertise(WeaponAttackType attack)
{
    if (attack == RANGED_ATTACK)
    {
        return;
    }

    int32 expertise = int32(GetRatingBonusValue(CR_EXPERTISE));

    Item* weapon = GetWeaponForAttack(attack);

    UnitAuras::AuraList const& expAuras = Auras().GetAurasByType(SPELL_AURA_MOD_EXPERTISE);
    for (UnitAuras::AuraList::const_iterator itr = expAuras.begin(); itr != expAuras.end(); ++itr)
    {
        // item neutral spell
        if ((*itr)->GetSpellProto()->GetEquippedItemClass() == -1)
        {
            expertise += (*itr)->GetModifier()->m_amount;
        }
        // item dependent spell
        else if (weapon && weapon->IsFitToSpellRequirements((*itr)->GetSpellProto()))
        {
            expertise += (*itr)->GetModifier()->m_amount;
        }
    }

    if (expertise < 0)
    {
        expertise = 0;
    }

    switch (attack)
    {
        case BASE_ATTACK: SetUInt32Value(PLAYER_EXPERTISE, expertise);         break;
        case OFF_ATTACK:  SetUInt32Value(PLAYER_OFFHAND_EXPERTISE, expertise); break;
        default: break;
    }
}

void Player::UpdateArmorPenetration()
{
    m_armorPenetrationPct = GetRatingBonusValue(CR_ARMOR_PENETRATION);
}

void Player::ApplyManaRegenBonus(int32 amount, bool apply)
{
    m_baseManaRegen += apply ? amount : -amount;
    UpdateManaRegen();
}

void Player::ApplyHealthRegenBonus(int32 amount, bool apply)
{
    m_baseHealthRegen += apply ? amount : -amount;
}

/**
 * @brief Recalculates player mana regeneration values.
 */
void Player::UpdateManaRegen()
{
    // without mana the fields at index 0 are another power's (focus, rage, energy)
    if (GetPowerIndex(POWER_MANA) == INVALID_POWER_INDEX)
    {
        return;
    }

    float base_regen = GetCreateMana() * 0.01f;

    // Mana regen from spirit and intellect
    float spirit_regen = sqrt(GetStat(STAT_INTELLECT)) * OCTRegenMPPerSpirit();
    // Apply PCT bonus from SPELL_AURA_MOD_POWER_REGEN_PERCENT aura on spirit base regen
    spirit_regen *= Auras().GetTotalAuraMultiplierByMiscValue(SPELL_AURA_MOD_POWER_REGEN_PERCENT, POWER_MANA);

    // Mana regen from SPELL_AURA_MOD_POWER_REGEN aura
    float power_regen_mp5 = Auras().GetTotalAuraModifierByMiscValue(SPELL_AURA_MOD_POWER_REGEN, POWER_MANA) / 5.0f;

    // Get bonus from SPELL_AURA_MOD_MANA_REGEN_FROM_STAT aura
    UnitAuras::AuraList const& regenAura = Auras().GetAurasByType(SPELL_AURA_MOD_MANA_REGEN_FROM_STAT);
    for (UnitAuras::AuraList::const_iterator i = regenAura.begin(); i != regenAura.end(); ++i)
    {
        Modifier* mod = (*i)->GetModifier();
        power_regen_mp5 += GetStat(Stats(mod->m_miscvalue)) * mod->m_amount / 500.0f;
    }

    // Set regen rate in cast state apply only on spirit based regen
    int32 modManaRegenInterrupt = Auras().GetTotalAuraModifier(SPELL_AURA_MOD_MANA_REGEN_INTERRUPT);
    if (modManaRegenInterrupt > 100)
    {
        modManaRegenInterrupt = 100;
    }

    SetStatFloatValue(UNIT_FIELD_POWER_REGEN_INTERRUPTED_FLAT_MODIFIER, base_regen + power_regen_mp5 + spirit_regen * modManaRegenInterrupt / 100.0f);
    SetStatFloatValue(UNIT_FIELD_POWER_REGEN_FLAT_MODIFIER, base_regen + 0.001f + power_regen_mp5 + spirit_regen);
}

namespace
{
    /// The spells of `player`'s MASTERY auras into `auraSpells`, and every mastery and primary spell of his class's
    /// talent trees into `treeSpells`.
    void MasterySpellsOf(Player const& player, std::vector<uint32>& auraSpells, std::vector<uint32>& treeSpells)
    {
        UnitAuras::AuraList const& auras = player.Auras().GetAurasByType(SPELL_AURA_MASTERY);
        for (UnitAuras::AuraList::const_iterator i = auras.begin(); i != auras.end(); ++i)
        {
            auraSpells.push_back((*i)->GetId());
        }
        uint32 const* tabs = GetTalentTabPages(player.getClass());
        for (uint32 i = 0; i < MAX_TALENT_TABS; ++i)
        {
            if (std::vector<uint32> const* mastery = GetTalentTreeMasterySpells(tabs[i]))
            {
                treeSpells.insert(treeSpells.end(), mastery->begin(), mastery->end());
            }
            if (std::vector<uint32> const* primary = GetTalentTreePrimarySpells(tabs[i]))
            {
                treeSpells.insert(treeSpells.end(), primary->begin(), primary->end());
            }
        }
    }
}

void Player::UpdateMasteryAuras()
{
    if (!Auras().HasAuraType(SPELL_AURA_MASTERY))
    {
        SetFloatValue(PLAYER_MASTERY, 0.0f);
        UpdateBlockPercentage();
        return;
    }

    // the mastery is 0 until he holds his class's Mastery passive, his rating and his trees' own MASTERY auras too;
    // the trees' mastery effects below then take 0 as well
    std::vector<uint32> auraSpells;
    std::vector<uint32> treeSpells;
    MasterySpellsOf(*this, auraSpells, treeSpells);
    float masteryValue = Combat::MasteryCounts(auraSpells, treeSpells) ?
                         Auras().GetTotalAuraModifier(SPELL_AURA_MASTERY) + GetRatingBonusValue(CR_MASTERY) : 0.0f;
    SetFloatValue(PLAYER_MASTERY, masteryValue);

    std::vector<uint32> const* masterySpells = GetTalentTreeMasterySpells(m_talentMgr->PrimaryTree(m_talentMgr->ActiveSpec()));
    if (!masterySpells)
    {
        UpdateBlockPercentage();
        return;
    }

    for (uint32 i = 0; i < masterySpells->size(); ++i)
    {
        SpellAuraHolder* holder = Auras().GetSpellAuraHolder(masterySpells->at(i));
        if (!holder)
        {
            continue;
        }

        SpellEntry const* spellEntry = holder->GetSpellProto();

        for (uint32 j = 0; j < MAX_EFFECT_INDEX; ++j)
        {
            Aura* aura = holder->GetAuraByEffectIndex(SpellEffectIndex(j));
            if (!aura)
            {
                continue;
            }

            float const masteryCoefficient = MasteryCoefficient(spellEntry, aura->GetSpellEffect());
            if (!masteryCoefficient)
            {
                continue;
            }

            float const amount = Combat::MasteryAmount(masteryCoefficient, masteryValue);
            Modifier const* mod = aura->GetModifier();
            if ((mod->m_auraname == SPELL_AURA_ADD_FLAT_MODIFIER || mod->m_auraname == SPELL_AURA_ADD_PCT_MODIFIER) &&
                mod->m_miscvalue < MAX_SPELLMOD)
            {
                // a spell modifier is listed again with the new value, so the sums and the client's packet carry it
                aura->RelistModifierValue(amount);
                continue;
            }

            // taken off with the old value and put on with the new one, so that both sides of each see one number
            aura->ApplyModifier(false, false);
            if (Aura::KeepsMasteryFraction(mod->m_auraname))
            {
                aura->SetModifierValue(amount);
            }
            else
            {
                aura->GetModifier()->m_amount = int32(amount);
            }
            aura->ApplyModifier(true, false);
        }
    }
}

/**
 * @brief Applies all aura and item stat bonuses, then updates derived stats.
 */
void Player::_ApplyAllStatBonuses()
{
    SetCanModifyStats(false);

    Auras()._ApplyAllAuraMods();
    _ApplyAllItemMods();
    m_inventoryMgr->GetSkillEnchantments().Release(*this);

    SetCanModifyStats(true);

    UpdateAllStats();
}

/**
 * @brief Removes all aura and item stat bonuses, then updates derived stats.
 */
void Player::_RemoveAllStatBonuses()
{
    SetCanModifyStats(false);

    m_inventoryMgr->GetSkillEnchantments().Hold();          // until _ApplyAllStatBonuses
    _RemoveAllItemMods();
    Auras()._RemoveAllAuraMods();

    SetCanModifyStats(true);

    UpdateAllStats();
}

/*#######################################
########                         ########
########    MOBS STAT SYSTEM     ########
########                         ########
#######################################*/

/**
 * @brief Creature stat updates are handled elsewhere.
 *
 * @param stat The stat to update.
 * @return true.
 */
bool Creature::UpdateStats(Stats /*stat*/)
{
    return true;
}

/**
 * @brief Recalculates all creature stats and derived combat values.
 *
 * @return true.
 */
bool Creature::UpdateAllStats()
{
    UpdateMaxHealth();
    UpdateAttackPowerAndDamage();

    for (uint32 i = POWER_MANA; i < MAX_POWERS; ++i)
    {
        UpdateMaxPower(Powers(i));
    }

    for (int i = SPELL_SCHOOL_NORMAL; i < MAX_SPELL_SCHOOL; ++i)
    {
        UpdateResistances(i);
    }

    Combat::WriteCreatureManaRegen(*this);
    return true;
}

/**
 * @brief Updates creature resistances for one school.
 *
 * @param school The spell school to update.
 */
void Creature::UpdateResistances(uint32 school)
{
    if (school > SPELL_SCHOOL_NORMAL)
    {
        float value  = GetTotalAuraModValue(UnitMods(UNIT_MOD_RESISTANCE_START + school));
        SetResistance(SpellSchools(school), int32(value));
    }
    else
    {
        UpdateArmor();
    }
}

/**
 * @brief Recalculates creature armor.
 */
void Creature::UpdateArmor()
{
    float value = GetTotalAuraModValue(UNIT_MOD_ARMOR);
    SetArmor(int32(value));
}

/**
 * @brief Recalculates creature maximum health.
 */
void Creature::UpdateMaxHealth()
{
    float value = GetTotalAuraModValue(UNIT_MOD_HEALTH);
    SetMaxHealth((uint32)value);
}

/**
 * @brief Recalculates creature maximum power for one resource type.
 *
 * @param power The power type to update.
 */
void Creature::UpdateMaxPower(Powers power)
{
    MANGOS_ASSERT(power < MAX_POWERS);

    UnitMods unitMod = UnitMods(UNIT_MOD_POWER_START + power);

    float value  = GetTotalAuraModValue(unitMod);
    SetMaxPower(power, uint32(value));
}

/**
 * @brief Recalculates creature attack power and derived damage.
 *
 * @param ranged true to update ranged attack power; otherwise, melee.
 */
void Creature::UpdateAttackPowerAndDamage(bool ranged)
{
    UnitMods unitMod = ranged ? UNIT_MOD_ATTACK_POWER_RANGED : UNIT_MOD_ATTACK_POWER;

    uint16 index = UNIT_FIELD_ATTACK_POWER;
    uint16 index_mod = UNIT_FIELD_ATTACK_POWER_MOD_POS;
    uint16 index_mult = UNIT_FIELD_ATTACK_POWER_MULTIPLIER;

    if (ranged)
    {
        index = UNIT_FIELD_RANGED_ATTACK_POWER;
        index_mod = UNIT_FIELD_RANGED_ATTACK_POWER_MOD_POS;
        index_mult = UNIT_FIELD_RANGED_ATTACK_POWER_MULTIPLIER;
    }

    float base_attPower  = GetModifierValue(unitMod, BASE_VALUE) * GetModifierValue(unitMod, BASE_PCT);
    float attPowerMod = GetModifierValue(unitMod, TOTAL_VALUE);
    float attPowerMultiplier = GetModifierValue(unitMod, TOTAL_PCT) - 1.0f;

    SetInt32Value(index, (uint32)base_attPower);            // UNIT_FIELD_(RANGED)_ATTACK_POWER field
    SetInt32Value(index_mod, (uint32)attPowerMod);          // UNIT_FIELD_(RANGED)_ATTACK_POWER_MODS field
    SetFloatValue(index_mult, attPowerMultiplier);          // UNIT_FIELD_(RANGED)_ATTACK_POWER_MULTIPLIER field

    if (ranged)
    {
        return;
    }

    // automatically update weapon damage after attack power modification
    UpdateDamagePhysical(BASE_ATTACK);
    UpdateDamagePhysical(OFF_ATTACK);
}

/**
 * @brief Updates creature physical damage values for one attack type.
 *
 * @param attType The attack type to update.
 */
void Creature::UpdateDamagePhysical(WeaponAttackType attType)
{
    if (attType > OFF_ATTACK)
    {
        return;
    }

    UnitMods unitMod = (attType == BASE_ATTACK ? UNIT_MOD_DAMAGE_MAINHAND : UNIT_MOD_DAMAGE_OFFHAND);

    /* difference in AP between current attack power and base value from DB */
    float att_pwr_change = GetTotalAttackPowerValue(attType) - GetCreatureInfo()->MeleeAttackPower;
    float base_value  = GetModifierValue(unitMod, BASE_VALUE) + (att_pwr_change * Combat().GetAPMultiplier(attType, false) / 14.0f);
    float base_pct    = GetModifierValue(unitMod, BASE_PCT);
    float total_value = GetModifierValue(unitMod, TOTAL_VALUE);
    float total_pct   = GetModifierValue(unitMod, TOTAL_PCT);
    float dmg_multiplier = GetCreatureInfo()->DamageMultiplier;

    float weapon_mindamage = GetWeaponDamageRange(attType, MINDAMAGE);
    float weapon_maxdamage = GetWeaponDamageRange(attType, MAXDAMAGE);

    float mindamage = ((base_value + weapon_mindamage) * dmg_multiplier * base_pct + total_value) * total_pct;
    float maxdamage = ((base_value + weapon_maxdamage) * dmg_multiplier * base_pct + total_value) * total_pct;

    SetStatFloatValue(attType == BASE_ATTACK ? UNIT_FIELD_MINDAMAGE : UNIT_FIELD_MINOFFHANDDAMAGE, mindamage);
    SetStatFloatValue(attType == BASE_ATTACK ? UNIT_FIELD_MAXDAMAGE : UNIT_FIELD_MAXOFFHANDDAMAGE, maxdamage);
}

/*#######################################
########                         ########
########    PETS STAT SYSTEM     ########
########                         ########
#######################################*/

/**
 * @brief Recalculates one pet stat and dependent values.
 *
 * @param stat The stat to update.
 * @return true if the stat was updated; otherwise, false.
 */
bool Pet::UpdateStats(Stats stat)
{
    if (stat > STAT_SPIRIT)
    {
        return false;
    }

    // value = ((base_value * base_pct) + total_value) * total_pct
    float value  = GetTotalStatValue(stat);

    Unit* owner = GetOwner();
    // a hunter's pet, a warlock's demon and a death knight's ghoul take their numbers from their owner through their
    // scaling passives (UpdateOwnerScaling), not through a share of his stamina and intellect
    // (nor does a pet with a share of its owner's maximums: UpdateMaxHealth and UpdateMaxPower take them whole)
    bool const ownerShare = Combat::PetOwnerShareOf(GetEntry()) != nullptr;
    if (stat == STAT_STAMINA)
    {
        // a guardian takes none of its owner's stamina: its health is the number it was summoned or given with
        if (owner && !FollowsOwnerByPassives() && !ownerShare && !IsGuardianPet())
        {
            value += float(owner->GetStat(stat)) * 0.3f;
        }
    }
    // mage's pets gain 30% of owner's intellect
    else if (stat == STAT_INTELLECT && getPetType() == SUMMON_PET)
    {
        if (owner && owner->getClass() == CLASS_MAGE && !ownerShare)
        {
            value += float(owner->GetStat(stat)) * 0.3f;
        }
    }

    SetStat(stat, int32(value));

    switch (stat)
    {
        case STAT_STRENGTH:         UpdateAttackPowerAndDamage();        break;
        case STAT_AGILITY:          UpdateArmor();                       break;
        case STAT_STAMINA:          UpdateMaxHealth();                   break;
        case STAT_INTELLECT:        UpdateMaxPower(POWER_MANA);          break;
        case STAT_SPIRIT:
        default:
            break;
    }

    return true;
}

/**
 * @brief Recalculates all pet stats and derived values.
 *
 * @return true.
 */
bool Pet::UpdateAllStats()
{
    for (int i = STAT_STRENGTH; i < MAX_STATS; ++i)
    {
        UpdateStats(Stats(i));
    }

    for (uint32 i = POWER_MANA; i < MAX_POWERS; ++i)
    {
        UpdateMaxPower(Powers(i));
    }

    for (int i = SPELL_SCHOOL_NORMAL; i < MAX_SPELL_SCHOOL; ++i)
    {
        UpdateResistances(i);
    }

    return true;
}

/**
 * @brief Updates pet resistances for one school.
 *
 * @param school The spell school to update.
 */
void Pet::UpdateResistances(uint32 school)
{
    if (school > SPELL_SCHOOL_NORMAL)
    {
        float value  = GetTotalAuraModValue(UnitMods(UNIT_MOD_RESISTANCE_START + school));

        Unit* owner = GetOwner();
        // warlock pets gain 40% of owner's resistance (a hunter's pet through its scaling passives)
        if (owner && getPetType() == SUMMON_PET && owner->getClass() == CLASS_WARLOCK)
        {
            value += float(owner->GetResistance(SpellSchools(school))) * 0.4f;
        }

        SetResistance(SpellSchools(school), int32(value));
    }
    else
    {
        UpdateArmor();
    }
}

/**
 * @brief Recalculates pet armor.
 */
void Pet::UpdateArmor()
{
    float value = 0.0f;
    float bonus_armor = 0.0f;
    UnitMods unitMod = UNIT_MOD_ARMOR;

    Unit* owner = GetOwner();
    // warlock pets gain 35% of owner's armor value (a hunter's pet through its scaling passives)
    if (owner && getPetType() == SUMMON_PET && owner->getClass() == CLASS_WARLOCK)
    {
        bonus_armor = 0.35f * float(owner->GetArmor());
    }

    value  = GetModifierValue(unitMod, BASE_VALUE);
    value *= GetModifierValue(unitMod, BASE_PCT);
    value += GetStat(STAT_AGILITY) * 2.0f;
    value += GetModifierValue(unitMod, TOTAL_VALUE) + bonus_armor;
    value *= GetModifierValue(unitMod, TOTAL_PCT);

    SetArmor(int32(value));
}

/**
 * @brief Recalculates pet maximum health.
 */
void Pet::UpdateMaxHealth()
{
    UnitMods unitMod = UNIT_MOD_HEALTH;
    float stamina = GetStat(STAT_STAMINA) - GetCreateStat(STAT_STAMINA);

    // a pet with a share of its owner's maximum health takes the base from it (a player owner's alone)
    uint32 createHealth = GetCreateHealth();
    bool followsOwner = false;
    if (Combat::PetOwnerShare const* share = Combat::PetOwnerShareOf(GetEntry()))
    {
        Unit const* owner = GetOwner();
        if (owner && owner->GetTypeId() == TYPEID_PLAYER)
        {
            createHealth = Combat::PetMaxFromOwner(createHealth, owner->GetMaxHealth(), share->health);
            followsOwner = true;
        }
    }

    bool const huntersPet = getPetType() == HUNTER_PET && FollowsOwnerByPassives();

    float value   = GetModifierValue(unitMod, BASE_VALUE) + createHealth;
    value  *= GetModifierValue(unitMod, BASE_PCT);
    value  += GetModifierValue(unitMod, TOTAL_VALUE) + stamina * Combat::PetHealthPerStamina(GetEntry(), huntersPet);
    value  *= GetModifierValue(unitMod, TOTAL_PCT);

    // the maximum is set only on a change: setting it reports a group fact for a controlled pet, and this runs on
    // every update of a pet that follows its owner
    uint32 const oldMax = GetMaxHealth();
    uint32 const newMax = uint32(value);
    if (newMax == oldMax)
    {
        return;
    }
    uint32 const oldHealth = GetHealth();
    SetMaxHealth(newMax);

    // The retail 4.3.4 sniff (build 15595): a full Water Elemental stays full when its owner's maximum health rises or
    // falls, and one below full moves by exactly the change (72471 -> 71751 as the maximum fell 76814 -> 76094).
    if (followsOwner && oldMax != 0 && IsAlive())
    {
        int64 const moved = int64(oldHealth) + int64(newMax) - int64(oldMax);
        SetHealth(uint32(std::min<int64>(std::max<int64>(moved, 1), newMax)));
    }
    else if (huntersPet && oldMax != 0 && IsAlive())
    {
        SetHealth(Combat::PetHealthKept(oldHealth, oldMax, newMax));
    }
}

/**
 * @brief Recalculates pet maximum power for one resource type.
 *
 * @param power The power type to update.
 */
void Pet::UpdateMaxPower(Powers power)
{
    MANGOS_ASSERT(power < MAX_POWERS);

    UnitMods unitMod = UnitMods(UNIT_MOD_POWER_START + power);

    float addValue = (power == POWER_MANA) ? GetStat(STAT_INTELLECT) - GetCreateStat(STAT_INTELLECT) : 0.0f;

    // a pet with a share of its owner's maximum mana takes the base from it (a player owner's alone)
    uint32 createPower = GetCreateMaxPowers(power);
    bool followsOwner = false;
    if (power == POWER_MANA)
    {
        if (Combat::PetOwnerShare const* share = Combat::PetOwnerShareOf(GetEntry()))
        {
            Unit const* owner = GetOwner();
            if (owner && owner->GetTypeId() == TYPEID_PLAYER)
            {
                createPower = Combat::PetMaxFromOwner(createPower, owner->GetMaxPower(POWER_MANA), share->mana);
                followsOwner = true;
            }
        }
    }

    float value  = GetModifierValue(unitMod, BASE_VALUE) + createPower;
    value *= GetModifierValue(unitMod, BASE_PCT);
    value += GetModifierValue(unitMod, TOTAL_VALUE) +  addValue * 15.0f;
    value *= GetModifierValue(unitMod, TOTAL_PCT);

    // a warlock's demon whose mana was full stays full as its scaling passive raises the maximum
    bool const keepFull = power == POWER_MANA && IsWarlockDemon() && GetPower(power) == GetMaxPower(power);

    // the maximum is set only on a change (see UpdateMaxHealth); the demon's keepFull below still runs
    uint32 const oldMax = GetMaxPower(power);
    uint32 const newMax = uint32(value);
    uint32 const oldPower = GetPower(power);
    if (newMax != oldMax)
    {
        SetMaxPower(power, newMax);

        // as for health: a full elemental stays full, one below full moves by the change of its maximum mana
        if (followsOwner && oldMax != 0)
        {
            int64 const moved = int64(oldPower) + int64(newMax) - int64(oldMax);
            SetPower(power, uint32(std::min<int64>(std::max<int64>(moved, 0), newMax)));
        }
    }
    if (keepFull)
    {
        SetPower(power, GetMaxPower(power));
    }
}

/**
 * @brief Recalculates pet attack power and derived damage.
 *
 * @param ranged true to update ranged attack power; otherwise, melee.
 */
void Pet::UpdateAttackPowerAndDamage(bool ranged)
{
    if (ranged)
    {
        return;
    }

    // a summoned guardian's attack power is the field its summon or its AI wrote; only its damage is reckoned again
    if (IsGuardianPet() && CanModifyStats())
    {
        UpdateDamagePhysical(BASE_ATTACK);
        return;
    }

    float val = 0.0f;
    UnitMods unitMod = UNIT_MOD_ATTACK_POWER;

    if (GetEntry() == 416)                                  // imp's attack power
    {
        val = GetStat(STAT_STRENGTH) - 10.0f;
    }
    else
    {
        val = 2 * GetStat(STAT_STRENGTH) - 20.0f;
    }

    Unit* owner = GetOwner();
    if (owner && owner->GetTypeId() == TYPEID_PLAYER)
    {
        // a hunter's pet and a warlock's demon add nothing here: their owner's attack or spell power reaches them
        // through the attack power and spell damage auras of their scaling passives (Pet::UpdateOwnerScaling)
        // water elementals benefit from mage's frost damage
        if (getPetType() == SUMMON_PET && owner->getClass() == CLASS_MAGE)
        {
            int32 frost = int32(owner->GetUInt32Value(PLAYER_FIELD_MOD_DAMAGE_DONE_POS + SPELL_SCHOOL_FROST)) - owner->GetUInt32Value(PLAYER_FIELD_MOD_DAMAGE_DONE_NEG + SPELL_SCHOOL_FROST);
            if (frost < 0)
            {
                frost = 0;
            }
            SetBonusDamage(int32(frost * 0.4f));
        }
    }

    SetModifierValue(UNIT_MOD_ATTACK_POWER, BASE_VALUE, val);

    // in BASE_VALUE of UNIT_MOD_ATTACK_POWER for creatures we store data of meleeattackpower field in DB
    float base_attPower  = GetModifierValue(unitMod, BASE_VALUE) * GetModifierValue(unitMod, BASE_PCT);
    float attPowerMod = GetModifierValue(unitMod, TOTAL_VALUE);
    float attPowerMultiplier = GetModifierValue(unitMod, TOTAL_PCT) - 1.0f;

    // UNIT_FIELD_(RANGED)_ATTACK_POWER field
    SetInt32Value(UNIT_FIELD_ATTACK_POWER, (int32)base_attPower);
    // UNIT_FIELD_(RANGED)_ATTACK_POWER_MODS field
    SetInt32Value(UNIT_FIELD_ATTACK_POWER_MOD_POS, (int32)attPowerMod);
    // UNIT_FIELD_(RANGED)_ATTACK_POWER_MULTIPLIER field
    SetFloatValue(UNIT_FIELD_ATTACK_POWER_MULTIPLIER, attPowerMultiplier);

    // automatically update weapon damage after attack power modification
    UpdateDamagePhysical(BASE_ATTACK);
}

/**
 * @brief Updates pet physical damage for the main attack.
 *
 * @param attType The attack type to update.
 */
void Pet::UpdateDamagePhysical(WeaponAttackType attType)
{
    if (attType > BASE_ATTACK)
    {
        return;
    }

    UnitMods unitMod = UNIT_MOD_DAMAGE_MAINHAND;

    // a ghoul's share of its attack power goes by its template's swing, a hunter pet's by the swing every hunter pet has,
    // so that haste never weakens its damage
    uint32 const swing = getPetType() == HUNTER_PET ? BASE_ATTACK_TIME
                         : FollowsOwnerByPassives() && !IsWarlockDemon() ? GetCreatureInfo()->MeleeBaseAttackTime
                         : m_powerSwingMs ? m_powerSwingMs : GetAttackTime(BASE_ATTACK);
    float att_speed = float(swing) / 1000.0f;

    float base_value  = GetModifierValue(unitMod, BASE_VALUE) + GetTotalAttackPowerValue(attType) / 14.0f * att_speed;
    float base_pct    = GetModifierValue(unitMod, BASE_PCT);
    float total_value = GetModifierValue(unitMod, TOTAL_VALUE);
    float total_pct   = GetModifierValue(unitMod, TOTAL_PCT);

    float weapon_mindamage = GetWeaponDamageRange(BASE_ATTACK, MINDAMAGE);
    float weapon_maxdamage = GetWeaponDamageRange(BASE_ATTACK, MAXDAMAGE);

    float mindamage = ((base_value + weapon_mindamage) * base_pct + total_value) * total_pct;
    float maxdamage = ((base_value + weapon_maxdamage) * base_pct + total_value) * total_pct;

    SetStatFloatValue(UNIT_FIELD_MINDAMAGE, mindamage);
    SetStatFloatValue(UNIT_FIELD_MAXDAMAGE, maxdamage);
}

namespace
{
    /// The auras that speed a unit's main-hand swing.
    AuraType const SWING_HASTE_AURAS[] = { SPELL_AURA_MOD_MELEE_HASTE, SPELL_AURA_MOD_MELEE_RANGED_HASTE,
                                           SPELL_AURA_HASTE_ALL, SPELL_AURA_MOD_MELEE_ATTACK_SPEED,
                                           SPELL_AURA_MOD_ATTACKSPEED_2 };

    /// The haste buffs a whole raid takes, its guardians among them: Bloodlust, Heroism, Time Warp, Ancient Hysteria.
    uint32 const RAID_HASTE_BUFFS[] = { 2825, 32182, 80353, 90355 };

    /// Whether `unit` holds an aura that speeds its swing, of `spellId` or of its raid group `group` (0 for none).
    bool HoldsSwingHaste(Unit const& unit, uint32 spellId, uint32 group)
    {
        for (AuraType type : SWING_HASTE_AURAS)
        {
            for (Aura const* aura : unit.Auras().GetAurasByType(type))
            {
                if (aura->GetModifier()->m_amount > 0 &&
                    (aura->GetId() == spellId || (group && Spells::RaidEffectGroup(aura->GetId()) == group)))
                {
                    return true;
                }
            }
        }
        return false;
    }

    /// The auras that haste a unit's casts, which its cast haste field holds.
    AuraType const CAST_HASTE_AURAS[] = { SPELL_AURA_MOD_CASTING_SPEED_NOT_STACK, SPELL_AURA_HASTE_ALL,
                                          SPELL_AURA_HASTE_SPELLS };

    /// Whether `unit` holds an aura of `spellId` that hastes its casts.
    bool HastesCasts(Unit const& unit, uint32 spellId)
    {
        for (AuraType type : CAST_HASTE_AURAS)
        {
            for (Aura const* aura : unit.Auras().GetAurasByType(type))
            {
                if (aura->GetId() == spellId && aura->GetModifier()->m_amount > 0)
                {
                    return true;
                }
            }
        }
        return false;
    }
}

float Combat::HasteHeldByBoth(Unit const& pet, Unit const& owner)
{
    float factor = 1.0f;
    for (AuraType type : SWING_HASTE_AURAS)
    {
        for (Aura const* aura : pet.Auras().GetAurasByType(type))
        {
            int32 const amount = aura->GetModifier()->m_amount;
            if (amount > 0 && HastesCasts(owner, aura->GetId()))
            {
                factor *= (100.0f + float(amount)) / 100.0f;
            }
        }
    }
    return factor;
}

float Combat::SummonHasteFactor(Unit const& summon, Unit const& owner)
{
    float factor = MeleeHasteFactor(owner);
    for (AuraType type : SWING_HASTE_AURAS)
    {
        // of one raid group's auras only the strongest counts on the owner
        std::map<uint32, float> groups;
        std::map<uint32, float> kept;           // and the strongest of each group that the summon is not sped by
        for (Aura const* aura : owner.Auras().GetAurasByType(type))
        {
            float const amount = aura->ExactAmount();
            uint32 const group = Spells::RaidEffectGroup(aura->GetId());
            bool const raidBuff = std::find(std::begin(RAID_HASTE_BUFFS), std::end(RAID_HASTE_BUFFS), aura->GetId()) !=
                                  std::end(RAID_HASTE_BUFFS);
            if (amount <= 0.0f || (!raidBuff && !HoldsSwingHaste(summon, aura->GetId(), group)))
            {
                if (group && amount > 0.0f)
                {
                    kept[group] = std::max(kept[group], amount);
                }
                continue;
            }
            if (group)
            {
                groups[group] = std::max(groups[group], amount);
            }
            else
            {
                factor *= (100.0f + amount) / 100.0f;
            }
        }
        for (std::pair<uint32 const, float> const& strongest : groups)
        {
            // with the group's strongest taken away, a weaker one he holds counts on him again
            float const left = std::min(kept[strongest.first], strongest.second);
            factor *= (100.0f + strongest.second) / (100.0f + left);
        }
    }
    return factor;
}

/**
 * @brief Follows the owner of a hunter's pet, of a warlock's demon or of a death knight's ghoul: its scaling passives'
 * amounts, those of the passives its owner's modifiers fill and its haste.
 *
 * Each scaling passive the pet knows and holds (Spells::PetScalingPassive) that has an AuraAmount row, a demon's Tamed
 * Pet Passive (Spells::DemonMasteryPassive) and a hunter pet's passives that only modifiers fill
 * (Spells::HunterModifiedPassive), has the amount of each of its auras reckoned again as at the cast, base points
 * then rows, and an aura that holds another amount is applied again in place, one aura update sent for the passive. The
 * reckoning reads the owner's spell modifiers (Unit::GetSpellMods answers a pet's owner's), so that the owner's mastery
 * (Master Demonologist's modifier on the Tamed Pet Passives' class mask) reaches the demon at its next update after it
 * changes: a gear change, a rating buff, or a login that made the demon while the mastery was still 0. The owner's
 * mastery auras are not touched. A demon of a warlock with no Master Demonologist reckons 0 again, which its passive
 * already holds, so that nothing is applied or sent for it. The pet's cast haste is then its owner's (a ghoul's is
 * its owner's melee haste), and its main-hand swing time its template's by that haste (an integer haste aura could not
 * carry the sniffed demons' five digits), the cast speed following the haste's change and the swing damage reckoned
 * again. A hunter's pet takes its owner's cast haste as a demon does, and its main-hand swing time is every hunter
 * pet's 2000 ms by that haste times the haste both hold from one spell (Combat::HasteHeldByBoth), its own percents on
 * top; a demon's swing takes the haste both hold the same way. A mage's Water Elemental takes his cast haste as a demon does. A ghoul and a hunter's pet keep their health full across the re-apply; a hurt ghoul's moves by the change of
 * the maximum, a hurt hunter pet keeps its percentage (Combat::PetHealthKept), and its focus. Nothing
 * for any other pet; a guardian (the Infernal, the Doomguard) keeps the
 * amounts it was cast with.
 */
void Pet::UpdateOwnerScaling()
{
    if (!ScalesFromOwner())
    {
        return;
    }
    Unit* owner = GetOwner();
    SpellHandlerRegistry const& registry = SpellHandlerRegistry::Game();

    // the re-apply below takes an amount off before it puts the new one on, which drops the maximum mana to the base
    // for a moment and the mana with it: the demon keeps the mana it had, all of it when it was full
    uint32 const manaBefore = GetPower(POWER_MANA);
    bool const manaFull = manaBefore == GetMaxPower(POWER_MANA);
    // a ghoul's maximum health sits in a stamina aura, so the re-apply would cut its health to the base; a hunter pet's
    // maximum focus sits in a passive (Kindred Spirits), so the re-apply would cut its focus
    uint32 const focusBefore = GetPower(POWER_FOCUS);
    uint32 const healthBefore = GetHealth();
    uint32 const healthTop = GetMaxHealth();
    bool reapplied = false;

    for (PetSpellMap::const_iterator itr = m_spells.begin(); itr != m_spells.end(); ++itr)
    {
        // a scaling passive with an AuraAmount row, or a passive that follows the owner's mastery or talents (no row:
        // the AuraAmount dispatch below answers a miss for those)
        bool const scalingRow = Spells::PetScalingPassive(itr->first) && registry.Find<AuraAmountHook>(itr->first) != NULL;
        bool const modified = Spells::DemonMasteryPassive(itr->first) || Spells::HunterModifiedPassive(itr->first);
        if (itr->second.state == PETSPELL_REMOVED || (!scalingRow && !modified))
        {
            continue;
        }
        SpellAuraHolder* holder = Auras().GetSpellAuraHolder(itr->first);
        Unit* caster = holder ? holder->GetCaster() : NULL;
        if (!caster)
        {
            continue;
        }
        SpellEntry const* spellInfo = holder->GetSpellProto();
        bool changed = false;
        for (int i = 0; i < MAX_EFFECT_INDEX; ++i)
        {
            Aura* aura = holder->GetAuraByEffectIndex(SpellEffectIndex(i));
            if (!aura)
            {
                continue;
            }
            int32 basePoints = aura->GetBasePoints();
            int32 amount = caster->Combat().CalculateSpellDamage(this, spellInfo, SpellEffectIndex(i), &basePoints);
            AuraAmountContext amountCtx(caster, *this, *spellInfo, SpellEffectIndex(i), amount);
            registry.Dispatch<AuraAmountHook>(spellInfo->ID, amountCtx);
            amount *= int32(holder->GetStackAmount());
            if (amount != aura->GetModifier()->m_amount)
            {
                aura->ApplyModifier(false, true);
                aura->ChangeAmount(amount, false);
                aura->ApplyModifier(true, true);
                changed = true;
            }
        }
        if (changed)
        {
            holder->SendAuraUpdate(false);
            reapplied = true;
        }
    }

    if (reapplied)
    {
        uint32 const manaTop = GetMaxPower(POWER_MANA);
        SetPower(POWER_MANA, (manaFull || manaBefore > manaTop) ? manaTop : manaBefore);
        if (getPetType() == HUNTER_PET)
        {
            SetPower(POWER_FOCUS, std::min(focusBefore, GetMaxPower(POWER_FOCUS)));
        }
        if (getPetType() == HUNTER_PET)
        {
            if (IsAlive() && healthTop != 0)
            {
                SetHealth(Combat::PetHealthKept(healthBefore, healthTop, GetMaxHealth()));
            }
        }
        else if (!IsWarlockDemon())
        {
            int64 const moved = int64(healthBefore) + int64(GetMaxHealth()) - int64(healthTop);
            int64 const kept = healthBefore >= healthTop ? int64(GetMaxHealth())
                                                         : std::min<int64>(std::max<int64>(moved, 1), GetMaxHealth());
            SetHealth(uint32(kept));
        }
    }

    // the pet's cast haste is its owner's: its own haste auras give way to his, its own cast slows (a negative
    // casting speed or haste aura) stay on it; its swing time is its template's by his haste (a ghoul's by his melee
    // haste, which its cast haste field then holds too)
    float slowed = 1.0f;
    AuraType const castSpeedAuras[] = { SPELL_AURA_MOD_CASTING_SPEED_NOT_STACK, SPELL_AURA_HASTE_ALL,
                                        SPELL_AURA_HASTE_SPELLS, SPELL_AURA_SLOW_ALL };
    for (AuraType type : castSpeedAuras)
    {
        UnitAuras::AuraList const& auras = Auras().GetAurasByType(type);
        for (UnitAuras::AuraList::const_iterator i = auras.begin(); i != auras.end(); ++i)
        {
            int32 const amount = (*i)->GetModifier()->m_amount;
            if (amount < 0)
            {
                slowed *= (100.0f - float(amount)) / 100.0f;
            }
        }
    }
    bool const hunterPet = getPetType() == HUNTER_PET;
    bool const takesCastHaste = hunterPet || IsWarlockDemon() || owner->getClass() == CLASS_MAGE;
    float const ownerHaste = takesCastHaste ? owner->GetFloatValue(UNIT_MOD_CAST_HASTE) : Combat::MeleeHasteFactor(*owner);
    float const haste = ownerHaste * slowed;
    float const had = GetFloatValue(UNIT_MOD_CAST_HASTE);
    if (haste != had && haste > 0.0f && had > 0.0f)
    {
        SetFloatValue(UNIT_MOD_CAST_SPEED, GetFloatValue(UNIT_MOD_CAST_SPEED) * haste / had);
        SetFloatValue(UNIT_MOD_CAST_HASTE, haste);
        if (!hunterPet && !IsWarlockDemon())
        {
            SetAttackTime(BASE_ATTACK, DemonSwingTime(GetCreatureInfo()->MeleeBaseAttackTime, ownerHaste));
            UpdateDamagePhysical(BASE_ATTACK);
        }
    }
    // a demon's and a hunter pet's swing is set at every update, not at a change of its cast haste alone: an aura that
    // lands on the pet alone changes the haste both hold, which its own aura gives it and its owner's cast haste would
    // give it again (Bloodlust). A demon's damage goes by its swing, so it is reckoned again at a change; a hunter
    // pet's goes by the plain swing.
    if (IsWarlockDemon() && ownerHaste > 0.0f)
    {
        uint32 const swingMs = DemonSwingTime(GetCreatureInfo()->MeleeBaseAttackTime,
                                              ownerHaste * Combat::HasteHeldByBoth(*this, *owner));
        if (swingMs != GetAttackTime(BASE_ATTACK))
        {
            SetAttackTime(BASE_ATTACK, swingMs);
            UpdateDamagePhysical(BASE_ATTACK);
        }
    }
    if (hunterPet && ownerHaste > 0.0f)
    {
        SetAttackTime(BASE_ATTACK,
                      DemonSwingTime(BASE_ATTACK_TIME, ownerHaste * Combat::HasteHeldByBoth(*this, *owner)));
    }
}
