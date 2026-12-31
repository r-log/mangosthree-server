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

#include "entities/player/archaeology/PlayerArchaeology.h"
#include "entities/player/Player.h"
#include "entities/player/inventory/InventoryMgr.h"
#include "combat/RatingFromStat.h"
#include "data/records/Language.h"
#include "Database/DatabaseEnv.h"
#include "Log/Log.h"
#include "spells/data/SpellMgr.h"
#include "data/hooks/GameConfig.h"
#include "entities/object/UpdateMask.h"
#include "economy/SkillDiscovery.h"
#include "data/stores/FishingRules.h"
#include "data/world/QuestDef.h"
#include "maps/grid/GridNotifiersImpl.h"
#include "data/world/ObjectMgr.h"
#include "entities/creature/Pet.h"
#include "Utilities/Util.h"
#include "entities/player/achievements/AchievementMgr.h"
#include "spells/auras/SpellAuras.h"
#include "data/dbc/DBCStores.h"
#include "data/dbc/DB2Stores.h"
#include "entities/creature/Vehicle.h"
#include "data/world/DisableMgr.h"

#include <cmath>

namespace
{
    /// The two fields the client reads as the character's primary professions: a learned one takes
    /// the first free field, an unlearned one empties its own.
    void SetProfessionSkillLine(Player& player, uint32 skill, bool learned)
    {
        if (!IsPrimaryProfessionSkill(skill))
        {
            return;
        }

        for (uint32 i = 0; i < 2; ++i)
        {
            if (player.GetUInt32Value(PLAYER_PROFESSION_SKILL_LINE_1 + i) == (learned ? 0 : skill))
            {
                player.SetUInt32Value(PLAYER_PROFESSION_SKILL_LINE_1 + i, learned ? skill : 0);
                return;
            }
        }
    }
}

/**
 * @brief Applies or removes a base modifier affecting derived combat values.
 *
 * @param modGroup The modifier group to update.
 * @param modType The modifier type to apply.
 * @param amount The modifier amount.
 * @param apply True to apply the modifier; false to remove it.
 */
void Player::HandleBaseModValue(BaseModGroup modGroup, BaseModType modType, float amount, bool apply)
{
    if (modGroup >= BASEMOD_END || uint32(modType) >= MOD_END)
    {
        sLog.outError("ERROR in HandleBaseModValue(): nonexistent BaseModGroup of wrong BaseModType!");
        return;
    }

    float val = 1.0f;

    switch (modType)
    {
        case FLAT_MOD:
            m_auraBaseMod[modGroup][modType] += apply ? amount : -amount;
            break;
        case PCT_MOD:
            if (amount <= -100.0f)
            {
                amount = -200.0f;
            }

            val = (100.0f + amount) / 100.0f;
            m_auraBaseMod[modGroup][modType] *= apply ? val : (1.0f / val);
            break;
    }

    if (!CanModifyStats())
    {
        return;
    }

    switch (modGroup)
    {
        case CRIT_PERCENTAGE:              UpdateCritPercentage(BASE_ATTACK);                          break;
        case RANGED_CRIT_PERCENTAGE:       UpdateCritPercentage(RANGED_ATTACK);                        break;
        case OFFHAND_CRIT_PERCENTAGE:      UpdateCritPercentage(OFF_ATTACK);                           break;
        case SHIELD_BLOCK_DAMAGE_VALUE:    UpdateShieldBlockDamageValue();                             break;
        default: break;
    }
}

/**
 * @brief Gets a stored base modifier value.
 *
 * @param modGroup The modifier group to query.
 * @param modType The modifier type to query.
 * @return The stored modifier value.
 */
float Player::GetBaseModValue(BaseModGroup modGroup, BaseModType modType) const
{
    if (modGroup >= BASEMOD_END || uint32(modType) >= MOD_END)
    {
        sLog.outError("trial to access nonexistent BaseModGroup or wrong BaseModType!");
        return 0.0f;
    }

    if (modType == PCT_MOD && m_auraBaseMod[modGroup][PCT_MOD] <= 0.0f)
    {
        return 0.0f;
    }

    return m_auraBaseMod[modGroup][modType];
}

/**
 * @brief Gets the combined flat and percentage base modifier value for a group.
 *
 * @param modGroup The modifier group to query.
 * @return The total effective modifier value.
 */
float Player::GetTotalBaseModValue(BaseModGroup modGroup) const
{
    if (modGroup >= BASEMOD_END)
    {
        sLog.outError("wrong BaseModGroup in GetTotalBaseModValue()!");
        return 0.0f;
    }

    if (m_auraBaseMod[modGroup][PCT_MOD] <= 0.0f)
    {
        return 0.0f;
    }

    return m_auraBaseMod[modGroup][FLAT_MOD] * m_auraBaseMod[modGroup][PCT_MOD];
}

/**
 * @brief Computes the player's current shield block value.
 *
 * @return The effective shield block amount.
 */
uint32 Player::GetShieldBlockDamageValue() const
{
    float value = m_canBlock ? BASE_BLOCK_DAMAGE_PERCENT : 0;
    value = (value + m_auraBaseMod[SHIELD_BLOCK_DAMAGE_VALUE][FLAT_MOD]) * m_auraBaseMod[SHIELD_BLOCK_DAMAGE_VALUE][PCT_MOD];

    value = (value < 0) ? 0 : value;

    return uint32(value);
}

/**
 * @brief Calculates melee critical strike chance gained from agility.
 *
 * @return The melee crit contribution from agility.
 */
float Player::GetMeleeCritFromAgility()
{
    uint32 level = getLevel();
    uint32 pclass = getClass();

    if (level > GT_MAX_LEVEL) level = GT_MAX_LEVEL;

    GtChanceToMeleeCritBaseEntry const* critBase  = sGtChanceToMeleeCritBaseStore.LookupEntry(pclass - 1);
    GtChanceToMeleeCritEntry     const* critRatio = sGtChanceToMeleeCritStore.LookupEntry((pclass - 1) * GT_MAX_LEVEL + level - 1);
    if (critBase == NULL || critRatio == NULL)
    {
        return 0.0f;
    }

    float crit = critBase->base + GetStat(STAT_AGILITY) * critRatio->ratio;
    return crit * 100.0f;
}

/**
 * @brief Calculates dodge chance gained from agility.
 */
void Player::GetDodgeFromAgility(float& diminishing, float& nondiminishing)
{
    // 4.2.0: these classes no longer receive dodge from agility and have 5% base
    if (getClass() == CLASS_WARRIOR || getClass() == CLASS_PALADIN || getClass() == CLASS_DEATH_KNIGHT)
    {
        nondiminishing += 5.0f;
        return;
    }

    // Table for base dodge values
    const float dodge_base[MAX_CLASSES] =
    {
        0.036640f, // Warrior
        0.034943f, // Paladin
        -0.040873f, // Hunter
        0.020957f, // Rogue
        0.034178f, // Priest
        0.036640f, // DK
        0.021080f, // Shaman
        0.036587f, // Mage
        0.024211f, // Warlock
        0.0f,      // ??
        0.056097f  // Druid
    };
    // Crit/agility to dodge/agility coefficient multipliers; 3.2.0 increased required agility by 15%
    const float crit_to_dodge[MAX_CLASSES] =
    {
        0.85f / 1.15f,  // Warrior
        1.00f / 1.15f,  // Paladin
        1.11f / 1.15f,  // Hunter
        2.00f / 1.15f,  // Rogue
        1.00f / 1.15f,  // Priest
        0.85f / 1.15f,  // DK
        1.60f / 1.15f,  // Shaman
        1.00f / 1.15f,  // Mage
        0.97f / 1.15f,  // Warlock (?)
        0.0f,           // ??
        2.00f / 1.15f   // Druid
    };

    uint32 level = getLevel();
    uint32 pclass = getClass();

    if (level > GT_MAX_LEVEL) level = GT_MAX_LEVEL;

    // Dodge per agility is proportional to crit per agility, which is available from DBC files
    GtChanceToMeleeCritEntry  const* dodgeRatio = sGtChanceToMeleeCritStore.LookupEntry((pclass - 1) * GT_MAX_LEVEL + level - 1);
    if (dodgeRatio == NULL || pclass > MAX_CLASSES)
    {
        return;
    }

    // TODO: research if talents/effects that increase total agility by x% should increase non-diminishing part
    float base_agility = GetCreateStat(STAT_AGILITY) * m_auraModifiersGroup[UNIT_MOD_STAT_START + STAT_AGILITY][BASE_PCT];
    float bonus_agility = GetStat(STAT_AGILITY) - base_agility;
    // calculate diminishing (green in char screen) and non-diminishing (white) contribution
    diminishing += 100.0f * bonus_agility * dodgeRatio->ratio * crit_to_dodge[pclass - 1];
    nondiminishing += 100.0f * (dodge_base[pclass - 1] + base_agility * dodgeRatio->ratio * crit_to_dodge[pclass - 1]);
}

void Player::GetParryFromStrength(float& diminishing, float& nondiminishing)
{
    // other classes than these do not receive parry bonus from strength
    if (getClass() != CLASS_WARRIOR && getClass() != CLASS_PALADIN && getClass() != CLASS_DEATH_KNIGHT)
    {
        return;
    }

    float base_strength = GetCreateStat(STAT_STRENGTH) * m_auraModifiersGroup[UNIT_MOD_STAT_START + STAT_STRENGTH][BASE_PCT];
    float bonus_strength = GetStat(STAT_STRENGTH) - base_strength;
    // calculate diminishing (green in char screen) and non-diminishing (white) contribution
    diminishing += bonus_strength * GetRatingMultiplier(CR_PARRY) * 0.27f;
    nondiminishing += base_strength * GetRatingMultiplier(CR_PARRY) * 0.27f;
}

/**
 * @brief Calculates spell critical strike chance gained from intellect.
 *
 * @return The spell crit contribution from intellect.
 */
float Player::GetSpellCritFromIntellect()
{
    uint32 level = getLevel();
    uint32 pclass = getClass();

    if (level > GT_MAX_LEVEL) level = GT_MAX_LEVEL;

    GtChanceToSpellCritBaseEntry const* critBase  = sGtChanceToSpellCritBaseStore.LookupEntry(pclass - 1);
    GtChanceToSpellCritEntry     const* critRatio = sGtChanceToSpellCritStore.LookupEntry((pclass - 1) * GT_MAX_LEVEL + level - 1);
    if (critBase == NULL || critRatio == NULL)
    {
        return 0.0f;
    }

    float crit = critBase->base + GetStat(STAT_INTELLECT) * critRatio->ratio;
    return crit * 100.0f;
}

float Player::GetRatingMultiplier(CombatRating cr) const
{
    uint32 level = getLevel();

    if (level > GT_MAX_LEVEL) level = GT_MAX_LEVEL;

    GtCombatRatingsEntry const* Rating = sGtCombatRatingsStore.LookupEntry(cr * GT_MAX_LEVEL + level - 1);
    // gtOCTClassCombatRatingScalarStore.dbc starts with 1, CombatRating with zero, so cr+1
    GtOCTClassCombatRatingScalarEntry const* classRating = sGtOCTClassCombatRatingScalarStore.LookupEntry((getClass() - 1) * GT_MAX_RATING + cr + 1);
    if (!Rating || !classRating)
    {
        return 1.0f;                                        // By default use minimum coefficient (not must be called)
    }

    return classRating->Data / Rating->ratio;
}

float Player::GetRatingBonusValue(CombatRating cr) const
{
    return float(GetUInt32Value(PLAYER_FIELD_COMBAT_RATING_1 + cr)) * GetRatingMultiplier(cr);
}

float Player::GetExpertiseDodgeOrParryReduction(WeaponAttackType attType) const
{
    switch (attType)
    {
        case BASE_ATTACK:
            return GetUInt32Value(PLAYER_EXPERTISE) / 4.0f;
        case OFF_ATTACK:
            return GetUInt32Value(PLAYER_OFFHAND_EXPERTISE) / 4.0f;
        default:
            break;
    }
    return 0.0f;
}

/**
 * @brief Calculates health regeneration per spirit tick.
 *
 * @return The health regeneration value based on spirit and class.
 */
float Player::OCTRegenMPPerSpirit()
{
    // Cata 4.3.4: every mana-using spec regenerates from Spirit out of combat
    // (the 15595 client shows "mana regen from spirit" for all mana specs, no
    // role gate). The healer-only difference is the IN-COMBAT fraction, handled
    // by Meditation (SPELL_AURA_MOD_MANA_REGEN_INTERRUPT) in UpdateManaRegen --
    // a non-healer has modManaRegenInterrupt 0, so spirit regen is already
    // zeroed while casting. Gating it here too (a MoP behaviour) wrongly removed
    // non-healers' out-of-combat spirit regen.
    uint32 level = getLevel();
    uint32 pclass = getClass();

    if (level > GT_MAX_LEVEL) level = GT_MAX_LEVEL;

//    GtOCTRegenMPEntry     const *baseRatio = sGtOCTRegenMPStore.LookupEntry((pclass-1)*GT_MAX_LEVEL + level-1);
    GtRegenMPPerSptEntry  const* moreRatio = sGtRegenMPPerSptStore.LookupEntry((pclass - 1) * GT_MAX_LEVEL + level - 1);
    if (moreRatio == NULL)
    {
        return 0.0f;
    }

    // Formula get from PaperDollFrame script
    float spirit    = GetStat(STAT_SPIRIT);
    float regen     = spirit * moreRatio->ratio;
    return regen;
}

void Player::ApplyRatingMod(CombatRating cr, int32 value, bool apply)
{
    m_baseRatingValue[cr] += (apply ? value : -value);

    // explicit affected values
    switch (cr)
    {
        case CR_HASTE_MELEE:
        {
            float RatingChange = value * GetRatingMultiplier(cr);
            ApplyAttackTimePercentMod(BASE_ATTACK, RatingChange, apply);
            ApplyAttackTimePercentMod(OFF_ATTACK, RatingChange, apply);
            break;
        }
        case CR_HASTE_RANGED:
        {
            float RatingChange = value * GetRatingMultiplier(cr);
            ApplyAttackTimePercentMod(RANGED_ATTACK, RatingChange, apply);
            break;
        }
        case CR_HASTE_SPELL:
        {
            float RatingChange = value * GetRatingMultiplier(cr);
            ApplyCastTimePercentMod(RatingChange, apply);
            break;
        }
        default:
            break;
    }

    UpdateRating(cr);
}

void Player::UpdateRating(CombatRating cr)
{
    int32 amount = m_baseRatingValue[cr];
    // Apply bonus from SPELL_AURA_MOD_RATING_FROM_STAT
    // stat used stored in miscValueB for this aura
    UnitAuras::AuraList const& modRatingFromStat = Auras().GetAurasByType(SPELL_AURA_MOD_RATING_FROM_STAT);
    for (UnitAuras::AuraList::const_iterator i = modRatingFromStat.begin(); i != modRatingFromStat.end(); ++i)
        if ((*i)->GetMiscValue() & (1 << cr))
        {
            Stats const stat = Stats((*i)->GetMiscBValue());
            // The Spirit-to-hit talents count the Spirit gained from items and effects; the rest count the whole stat.
            if (stat == STAT_SPIRIT)
            {
                amount += Combat::RatingFromGainedStat(GetStat(stat), GetCreateStat(stat), (*i)->GetModifier()->m_amount);
            }
            else
            {
                amount += int32(GetStat(stat) * (*i)->GetModifier()->m_amount / 100.0f);
            }
        }
    if (amount < 0)
    {
        amount = 0;
    }
    SetUInt32Value(PLAYER_FIELD_COMBAT_RATING_1 + cr, uint32(amount));

    bool affectStats = CanModifyStats();

    switch (cr)
    {
        case CR_WEAPON_SKILL:                               // Implemented in UnitCombat::RollMeleeOutcomeAgainst
        case CR_DEFENSE_SKILL:
            break;
        case CR_DODGE:
            UpdateDodgePercentage();
            break;
        case CR_PARRY:
            UpdateParryPercentage();
            break;
        case CR_BLOCK:
            UpdateBlockPercentage();
            break;
        case CR_HIT_MELEE:
            UpdateMeleeHitChances();
            break;
        case CR_HIT_RANGED:
            UpdateRangedHitChances();
            break;
        case CR_HIT_SPELL:
            UpdateSpellHitChances();
            break;
        case CR_CRIT_MELEE:
            if (affectStats)
            {
                UpdateCritPercentage(BASE_ATTACK);
                UpdateCritPercentage(OFF_ATTACK);
            }
            break;
        case CR_CRIT_RANGED:
            if (affectStats)
            {
                UpdateCritPercentage(RANGED_ATTACK);
            }
            break;
        case CR_CRIT_SPELL:
            if (affectStats)
            {
                UpdateAllSpellCritChances();
            }
            break;
        case CR_RESILIENCE_DAMAGE_TAKEN:
            break;
        case CR_HASTE_MELEE:                                // Implemented in Player::ApplyRatingMod
        case CR_HASTE_RANGED:
        case CR_HASTE_SPELL:
            break;
        case CR_EXPERTISE:
            if (affectStats)
            {
                UpdateExpertise(BASE_ATTACK);
                UpdateExpertise(OFF_ATTACK);
            }
            break;
        case CR_ARMOR_PENETRATION:
            if (affectStats)
            {
                UpdateArmorPenetration();
            }
            break;
        case CR_MASTERY:
            UpdateMasteryAuras();
            break;
        // deprecated
        case CR_HIT_TAKEN_MELEE:
        case CR_HIT_TAKEN_RANGED:
        case CR_HIT_TAKEN_SPELL:
        case CR_CRIT_TAKEN_SPELL:
        case CR_CRIT_TAKEN_MELEE:
        case CR_WEAPON_SKILL_MAINHAND:
        case CR_WEAPON_SKILL_OFFHAND:
        case CR_WEAPON_SKILL_RANGED:
            break;
    }
}

void Player::UpdateAllRatings()
{
    for (int cr = 0; cr < MAX_COMBAT_RATING; ++cr)
    {
        UpdateRating(CombatRating(cr));
    }
}

/**
 * @brief Restores attack timers from currently equipped weapon delays.
 */
void Player::SetRegularAttackTime()
{
    for (int i = 0; i < MAX_ATTACK; ++i)
    {
        Item* tmpitem = GetWeaponForAttack(WeaponAttackType(i), true, false);
        if (tmpitem)
        {
            ItemPrototype const* proto = tmpitem->GetProto();
            if (proto->Delay)
            {
                SetAttackTime(WeaponAttackType(i), proto->Delay);
            }
            else
            {
                SetAttackTime(WeaponAttackType(i), BASE_ATTACK_TIME);
            }
        }
        else
        {
            SetAttackTime(WeaponAttackType(i), BASE_ATTACK_TIME);   // bare hands: not a form's swing time
        }
    }
}

// skill+step, checking for max value
bool Player::UpdateSkill(uint32 skill_id, uint32 step)
{
    if (!skill_id)
    {
        return false;
    }

    if (skill_id == SKILL_FIST_WEAPONS)
    {
        skill_id = SKILL_UNARMED;
    }

    SkillStatusMap::iterator itr = mSkillStatus.find(skill_id);
    if (itr == mSkillStatus.end() || itr->second.uState == SKILL_DELETED)
    {
        return false;
    }

    SkillStatusData &skillStatus = itr->second;
    if (skillStatus.uState == SKILL_DELETED)
    {
        return false;
    }

    uint16 field = itr->second.pos / 2;
    uint8 offset = itr->second.pos & 1; // itr->second.pos % 2

    uint16 value = GetUInt16Value(PLAYER_SKILL_RANK_0 + field, offset);
    uint16 max = GetUInt16Value(PLAYER_SKILL_MAX_RANK_0 + field, offset);

    if ((!max) || (!value) || (value >= max))
    {
        return false;
    }

    uint32 new_value = value + step;
    if (new_value > max)
    {
        new_value = max;
    }

    SetUInt16Value(PLAYER_SKILL_RANK_0 + field, offset, new_value);
    m_inventoryMgr->GetSkillEnchantments().Refresh(*this, skill_id);
    if (itr->second.uState != SKILL_NEW)
    {
        itr->second.uState = SKILL_CHANGED;
    }
    if (sSpellMgr.GetSkillAutoLearn().Crosses(skill_id, value, new_value))
    {
        learnSkillRewardedSpells(skill_id, new_value);
    }
    GetAchievementMgr().UpdateAchievementCriteria(ACHIEVEMENT_CRITERIA_TYPE_REACH_SKILL_LEVEL, skill_id);
    if (skill_id == SKILL_ARCHAEOLOGY)
    {
        PlayerArchaeology::Refresh(*this);
    }

    return true;
}

/**
 * @brief Calculates the configured chance to gain a skill point at the current value.
 *
 * @param SkillValue The player's current skill value.
 * @param GrayLevel The value at which gains become gray.
 * @param GreenLevel The value at which gains become green.
 * @param YellowLevel The value at which gains become yellow.
 * @return The gain chance scaled by ten.
 */
inline int SkillGainChance(uint32 SkillValue, uint32 GrayLevel, uint32 GreenLevel, uint32 YellowLevel)
{
    if (SkillValue >= GrayLevel)
    {
        return sGameConfig.getConfig(CONFIG_UINT32_SKILL_CHANCE_GREY) * 10;
    }
    if (SkillValue >= GreenLevel)
    {
        return sGameConfig.getConfig(CONFIG_UINT32_SKILL_CHANCE_GREEN) * 10;
    }
    if (SkillValue >= YellowLevel)
    {
        return sGameConfig.getConfig(CONFIG_UINT32_SKILL_CHANCE_YELLOW) * 10;
    }
    return sGameConfig.getConfig(CONFIG_UINT32_SKILL_CHANCE_ORANGE) * 10;
}

/**
 * @brief Attempts to increase a crafting skill based on a spell cast.
 *
 * @param spellid The crafting spell identifier.
 * @return True if the skill increased; otherwise, false.
 */
bool Player::UpdateCraftSkill(uint32 spellid)
{
    DEBUG_LOG("UpdateCraftSkill spellid %d", spellid);

    SkillLineAbilityMapBounds bounds = sSpellMgr.GetSkillLineAbilityMapBounds(spellid);

    for (SkillLineAbilityMap::const_iterator _spell_idx = bounds.first; _spell_idx != bounds.second; ++_spell_idx)
    {
        SkillLineAbilityEntry const* skill = _spell_idx->second;
        if (skill->SkillLine)
        {
            uint32 SkillValue = GetPureSkillValue(skill->SkillLine);

            // Alchemy Discoveries here
            SpellEntry const* spellEntry = sSpellStore.LookupEntry(spellid);
            if (spellEntry && spellEntry->GetMechanic() == MECHANIC_DISCOVERY)
            {
                if (uint32 discoveredSpell = GetSkillDiscoverySpell(skill->SkillLine, spellid, this))
                {
                    learnSpell(discoveredSpell, false);
                }
            }

            uint32 craft_skill_gain = sGameConfig.getConfig(CONFIG_UINT32_SKILL_GAIN_CRAFTING);
            if (!_spell_idx->second->NumSkillUps)
            {
                sLog.outError("Player::UpdateCraftSkill spell %u has characterPoints == 0!", spellid);
            }
            else
            {
                craft_skill_gain += skill->NumSkillUps - 1;
            }

            return UpdateSkillPro(skill->SkillLine, SkillGainChance(SkillValue,
                                  skill->TrivialSkillLineRankHigh,
                                  (skill->TrivialSkillLineRankHigh + skill->TrivialSkillLineRankLow) / 2,
                                  skill->TrivialSkillLineRankLow),
                                  craft_skill_gain);
        }
    }
    return false;
}

/**
 * @brief Attempts to increase a gathering skill using profession-specific gain rules.
 *
 * @param SkillId The skill identifier to update.
 * @param SkillValue The current skill value.
 * @param RedLevel The red difficulty threshold for the source.
 * @param Multiplicator An additional gain chance multiplier.
 * @return True if the skill increased; otherwise, false.
 */
bool Player::UpdateGatherSkill(uint32 SkillId, uint32 SkillValue, uint32 RedLevel, uint32 Multiplicator)
{
    DEBUG_LOG("UpdateGatherSkill(SkillId %d SkillLevel %d RedLevel %d)", SkillId, SkillValue, RedLevel);

    uint32 gathering_skill_gain = sGameConfig.getConfig(CONFIG_UINT32_SKILL_GAIN_GATHERING);

    // For skinning and Mining chance decrease with level. 1-74 - no decrease, 75-149 - 2 times, 225-299 - 8 times
    switch (SkillId)
    {
        case SKILL_HERBALISM:
        case SKILL_JEWELCRAFTING:
        case SKILL_INSCRIPTION:
            return UpdateSkillPro(SkillId, SkillGainChance(SkillValue, RedLevel + 100, RedLevel + 50, RedLevel + 25) * Multiplicator, gathering_skill_gain);
        case SKILL_SKINNING:
            if (sGameConfig.getConfig(CONFIG_UINT32_SKILL_CHANCE_SKINNING_STEPS) == 0)
            {
                return UpdateSkillPro(SkillId, SkillGainChance(SkillValue, RedLevel + 100, RedLevel + 50, RedLevel + 25) * Multiplicator, gathering_skill_gain);
            }
            else
            {
                return UpdateSkillPro(SkillId, (SkillGainChance(SkillValue, RedLevel + 100, RedLevel + 50, RedLevel + 25) * Multiplicator) >> (SkillValue / sGameConfig.getConfig(CONFIG_UINT32_SKILL_CHANCE_SKINNING_STEPS)), gathering_skill_gain);
            }
        case SKILL_MINING:
            if (sGameConfig.getConfig(CONFIG_UINT32_SKILL_CHANCE_MINING_STEPS) == 0)
            {
                return UpdateSkillPro(SkillId, SkillGainChance(SkillValue, RedLevel + 100, RedLevel + 50, RedLevel + 25) * Multiplicator, gathering_skill_gain);
            }
            else
            {
                return UpdateSkillPro(SkillId, (SkillGainChance(SkillValue, RedLevel + 100, RedLevel + 50, RedLevel + 25) * Multiplicator) >> (SkillValue / sGameConfig.getConfig(CONFIG_UINT32_SKILL_CHANCE_MINING_STEPS)), gathering_skill_gain);
            }
    }
    return false;
}

/**
 * @brief Attempts to increase the player's fishing skill.
 *
 * @return True if the skill increased; otherwise, false.
 */
bool Player::UpdateFishingSkill()
{
    DEBUG_LOG("UpdateFishingSkill");

    uint32 SkillValue = GetPureSkillValue(SKILL_FISHING);
    if (!SkillValue || SkillValue >= GetPureMaxSkillValue(SKILL_FISHING))
    {
        return false;
    }

    // every catch counts towards the next point, and the last one allowed always brings it
    FishingRules::SkillUp const up = FishingRules::SkillUpAt(SkillValue);
    if (++m_fishingCatches < up.atMost && rand_norm_f() >= up.chance)
    {
        return false;
    }
    m_fishingCatches = 0;

    uint32 gathering_skill_gain = sGameConfig.getConfig(CONFIG_UINT32_SKILL_GAIN_GATHERING);

    return UpdateSkillPro(SKILL_FISHING, 1000, gathering_skill_gain);
}

/**
 * @brief Attempts to increase a skill using an explicit percentage chance.
 *
 * @param SkillId The skill identifier to update.
 * @param Chance The gain chance in tenths of a percent.
 * @param step The amount to increase the skill by.
 * @return True if the skill increased; otherwise, false.
 */
bool Player::UpdateSkillPro(uint16 SkillId, int32 Chance, uint32 step)
{
    DEBUG_LOG("UpdateSkillPro(SkillId %d, Chance %3.1f%%)", SkillId, Chance / 10.0);
    if (!SkillId)
    {
        return false;
    }

    if (Chance <= 0)                                        // speedup in 0 chance case
    {
        DEBUG_LOG("Player::UpdateSkillPro Chance=%3.1f%% missed", Chance / 10.0);
        return false;
    }

    SkillStatusMap::iterator itr = mSkillStatus.find(SkillId);
    if (itr == mSkillStatus.end())
    {
        return false;
    }

    SkillStatusData &skillStatus = itr->second;
    if (skillStatus.uState == SKILL_DELETED)
    {
        return false;
    }

    uint16 field = skillStatus.pos / 2;
    uint8 offset = skillStatus.pos & 1; // skillStatus.pos % 2

    uint16 SkillValue = GetUInt16Value(PLAYER_SKILL_RANK_0 + field, offset);
    uint16 MaxValue = GetUInt16Value(PLAYER_SKILL_MAX_RANK_0 + field, offset);

    if (!MaxValue || !SkillValue || SkillValue >= MaxValue)
    {
        return false;
    }

    int32 Roll = irand(1, 1000);

    if (Roll <= Chance)
    {
        uint16 new_value = SkillValue + step;
        if (new_value > MaxValue)
        {
            new_value = MaxValue;
        }

        SetUInt16Value(PLAYER_SKILL_RANK_0 + field, offset, new_value);
        m_inventoryMgr->GetSkillEnchantments().Refresh(*this, SkillId);

        if (skillStatus.uState != SKILL_NEW)
        {
            skillStatus.uState = SKILL_CHANGED;
        }
        if (sSpellMgr.GetSkillAutoLearn().Crosses(SkillId, SkillValue, new_value))
        {
            learnSkillRewardedSpells(SkillId, new_value);
        }
        GetAchievementMgr().UpdateAchievementCriteria(ACHIEVEMENT_CRITERIA_TYPE_REACH_SKILL_LEVEL, SkillId);
        if (SkillId == SKILL_ARCHAEOLOGY)
        {
            PlayerArchaeology::Refresh(*this);              // a solve's points may open the next continent
        }
        DEBUG_LOG("Player::UpdateSkillPro Chance=%3.1f%% taken", Chance / 10.0);
        return true;
    }

    DEBUG_LOG("Player::UpdateSkillPro Chance=%3.1f%% missed", Chance / 10.0);
    return false;
}

/**
 * @brief Modifies the temporary or permanent bonus for a skill.
 *
 * @param skillid The skill identifier to modify.
 * @param val The bonus amount to add or remove.
 * @param talent True for permanent talent-based bonuses; false for temporary bonuses.
 */
void Player::ModifySkillBonus(uint32 skillid, int32 val, bool talent)
{
    SkillStatusMap::const_iterator itr = mSkillStatus.find(skillid);
    if (itr == mSkillStatus.end() || itr->second.uState == SKILL_DELETED)
    {
        return;
    }

    uint16 field = itr->second.pos / 2 + (talent ? PLAYER_SKILL_TALENT_0 : PLAYER_SKILL_MODIFIER_0);
    uint8 offset = itr->second.pos & 1; // itr->second.pos % 2

    uint16 bonus = GetUInt16Value(field, offset);

    SetUInt16Value(field, offset, bonus + val);
    m_inventoryMgr->GetSkillEnchantments().Refresh(*this, skillid);
}

/**
 * @brief Updates level-scaled skills to match the player's current level cap.
 */
void Player::UpdateSkillsForLevel()
{
    uint32 maxSkill = GetMaxSkillValueForLevel();

    for (SkillStatusMap::iterator itr = mSkillStatus.begin(); itr != mSkillStatus.end(); ++itr)
    {
        SkillStatusData &skillStatus = itr->second;
        if (skillStatus.uState == SKILL_DELETED)
        {
            continue;
        }

        uint32 pskill = itr->first;

        SkillLineEntry const* pSkill = sSkillLineStore.LookupEntry(pskill);
        if (!pSkill)
        {
            continue;
        }

        if (GetSkillRangeType(pSkill, false) != SKILL_RANGE_LEVEL)
        {
            continue;
        }
        // only weapons skills curently have SKILL_RANGE_LEVEL

        uint16 field = skillStatus.pos / 2;
        uint8 offset = skillStatus.pos & 1; // skillStatus.pos % 2

        uint16 max = GetUInt16Value(PLAYER_SKILL_MAX_RANK_0 + field, offset);

        /// update only level dependent max skill values
        if (max != 1)
        {
            SetUInt16Value(PLAYER_SKILL_MAX_RANK_0 + field, offset, maxSkill);
            if (skillStatus.uState != SKILL_NEW)
            {
                skillStatus.uState = SKILL_CHANGED;
            }
        }
    }

    if (HasSkill(SKILL_ARCHAEOLOGY))                        // a new level opens dig sites
    {
        PlayerArchaeology::Refresh(*this);
    }
}

/**
 * @brief Raises non-profession skills to their current maximum values.
 */
void Player::UpdateSkillsToMaxSkillsForLevel()
{
    for (SkillStatusMap::iterator itr = mSkillStatus.begin(); itr != mSkillStatus.end(); ++itr)
    {
        SkillStatusData &skillStatus = itr->second;
        if (skillStatus.uState == SKILL_DELETED)
        {
            continue;
        }

        uint32 pskill = itr->first;
        if (IsProfessionOrRidingSkill(pskill))
        {
            continue;
        }
        uint16 field = skillStatus.pos / 2;
        uint8 offset = skillStatus.pos & 1; // skillStatus.pos % 2

        uint16 max = GetUInt16Value(PLAYER_SKILL_MAX_RANK_0 + field, offset);

        if (max > 1)
        {
            SetUInt16Value(PLAYER_SKILL_RANK_0 + field, offset, max);
            if (skillStatus.uState != SKILL_NEW)
            {
                skillStatus.uState = SKILL_CHANGED;
            }
            GetAchievementMgr().UpdateAchievementCriteria(ACHIEVEMENT_CRITERIA_TYPE_REACH_SKILL_LEVEL, pskill);
        }
    }
}

// This functions sets a skill line value (and adds if doesn't exist yet)
// To "remove" a skill line, set it's values to zero
void Player::SetSkill(uint16 id, uint16 currVal, uint16 maxVal, uint16 step /*=0*/)
{
    if (!id)
    {
        return;
    }

    SkillStatusMap::iterator itr = mSkillStatus.find(id);

    // has skill
    if (itr != mSkillStatus.end() && itr->second.uState != SKILL_DELETED)
    {
        SkillStatusData &skillStatus = itr->second;
        uint16 field = skillStatus.pos / 2;
        uint8 offset = skillStatus.pos & 1; // itr->second.pos % 2
        if (currVal)
        {
            SetUInt16Value(PLAYER_SKILL_STEP_0 + field, offset, step);
            // update value
            SetUInt16Value(PLAYER_SKILL_RANK_0 + field, offset, currVal);
            SetUInt16Value(PLAYER_SKILL_MAX_RANK_0 + field, offset, maxVal);
            m_inventoryMgr->GetSkillEnchantments().Refresh(*this, id);
            if (skillStatus.uState != SKILL_NEW)
            {
                skillStatus.uState = SKILL_CHANGED;
            }
            learnSkillRewardedSpells(id, currVal);
            GetAchievementMgr().UpdateAchievementCriteria(ACHIEVEMENT_CRITERIA_TYPE_REACH_SKILL_LEVEL, id);
            GetAchievementMgr().UpdateAchievementCriteria(ACHIEVEMENT_CRITERIA_TYPE_LEARN_SKILL_LEVEL, id);
        }
        else                                                // remove
        {
            // clear skill fields
            SetUInt16Value(PLAYER_SKILL_LINEID_0 + field, offset, 0);
            SetUInt16Value(PLAYER_SKILL_STEP_0 + field, offset, 0);
            SetUInt16Value(PLAYER_SKILL_RANK_0 + field, offset, 0);
            SetUInt16Value(PLAYER_SKILL_MAX_RANK_0 + field, offset, 0);
            SetUInt16Value(PLAYER_SKILL_MODIFIER_0 + field, offset, 0);
            SetUInt16Value(PLAYER_SKILL_TALENT_0 + field, offset, 0);

            SetProfessionSkillLine(*this, id, false);

            // mark as deleted or simply remove from map if not saved yet
            if (skillStatus.uState != SKILL_NEW)
            {
                skillStatus.uState = SKILL_DELETED;
            }
            else
            {
                mSkillStatus.erase(itr);
            }
            m_inventoryMgr->GetSkillEnchantments().Refresh(*this, id);

            // remove all spells that related to this skill
            for (uint32 j = 0; j < sSkillLineAbilityStore.GetNumRows(); ++j)
                if (SkillLineAbilityEntry const* pAbility = sSkillLineAbilityStore.LookupEntry(j))
                    if (pAbility->SkillLine == id)
                    {
                        removeSpell(sSpellMgr.GetFirstSpellInChain(pAbility->Spell));
                    }
        }
        if (id == SKILL_ARCHAEOLOGY)                        // the rank or the whole skill changed
        {
            PlayerArchaeology::Refresh(*this);
        }
    }
    else if (currVal)                                       // add
    {
        for (int i = 0; i < PLAYER_MAX_SKILLS; ++i)
        {
            uint16 field = i / 2;
            uint8 offset = i & 1; // i % 2

            if (!GetUInt16Value(PLAYER_SKILL_LINEID_0 + field, offset))
            {
                SkillLineEntry const* pSkill = sSkillLineStore.LookupEntry(id);
                if (!pSkill)
                {
                    sLog.outError("Skill not found in SkillLineStore: skill #%u", id);
                    return;
                }

                SetUInt16Value(PLAYER_SKILL_LINEID_0 + field, offset, id);
                SetUInt16Value(PLAYER_SKILL_STEP_0 + field, offset, step);
                SetUInt16Value(PLAYER_SKILL_RANK_0 + field, offset, currVal);
                SetUInt16Value(PLAYER_SKILL_MAX_RANK_0 + field, offset, maxVal);
                SetProfessionSkillLine(*this, id, true);
                GetAchievementMgr().UpdateAchievementCriteria(ACHIEVEMENT_CRITERIA_TYPE_REACH_SKILL_LEVEL, id);
                GetAchievementMgr().UpdateAchievementCriteria(ACHIEVEMENT_CRITERIA_TYPE_LEARN_SKILL_LEVEL, id);

                // insert new entry or update if not deleted old entry yet
                if (itr != mSkillStatus.end())
                {
                    itr->second.pos = i;
                    itr->second.uState = SKILL_CHANGED;
                }
                else
                {
                    mSkillStatus.insert(SkillStatusMap::value_type(id, SkillStatusData(i, SKILL_NEW)));
                }

                // apply skill bonuses
                SetUInt16Value(PLAYER_SKILL_MODIFIER_0 + field, offset, 0);
                SetUInt16Value(PLAYER_SKILL_TALENT_0 + field, offset, 0);

                // temporary bonuses
                UnitAuras::AuraList const& mModSkill = Auras().GetAurasByType(SPELL_AURA_MOD_SKILL);
                for (UnitAuras::AuraList::const_iterator j = mModSkill.begin(); j != mModSkill.end(); ++j)
                    if ((*j)->GetModifier()->m_miscvalue == int32(id))
                    {
                        (*j)->ApplyModifier(true);
                    }

                // permanent bonuses
                UnitAuras::AuraList const& mModSkillTalent = Auras().GetAurasByType(SPELL_AURA_MOD_SKILL_TALENT);
                for (UnitAuras::AuraList::const_iterator j = mModSkillTalent.begin(); j != mModSkillTalent.end(); ++j)
                    if ((*j)->GetModifier()->m_miscvalue == int32(id))
                    {
                        (*j)->ApplyModifier(true);
                    }

                m_inventoryMgr->GetSkillEnchantments().Refresh(*this, id);

                // Learn all spells for skill
                learnSkillRewardedSpells(id, currVal);
                if (id == SKILL_ARCHAEOLOGY)
                {
                    PlayerArchaeology::Refresh(*this);
                }
                return;
            }
        }
    }
}

/**
 * @brief Checks whether the player currently has a skill line.
 *
 * @param skill The skill identifier to test.
 * @return True if the skill exists and is not deleted; otherwise, false.
 */
bool Player::HasSkill(uint32 skill) const
{
    if (!skill)
    {
        return false;
    }

    SkillStatusMap::const_iterator itr = mSkillStatus.find(skill);
    return (itr != mSkillStatus.end() && itr->second.uState != SKILL_DELETED);
}

uint16 Player::GetSkillStep(uint16 skill) const
{
    if (!skill)
    {
        return 0;
    }

    SkillStatusMap::const_iterator itr = mSkillStatus.find(skill);
    if (itr == mSkillStatus.end() || itr->second.uState == SKILL_DELETED)
    {
        return 0;
    }

    return GetUInt16Value(PLAYER_SKILL_STEP_0 + itr->second.pos / 2, itr->second.pos & 1);
}

/**
 * @brief Gets the total current value of a skill including bonuses.
 *
 * @param skill The skill identifier to query.
 * @return The current effective skill value.
 */
uint16 Player::GetSkillValue(uint32 skill) const
{
    if (!skill)
    {
        return 0;
    }

    SkillStatusMap::const_iterator itr = mSkillStatus.find(skill);
    if (itr == mSkillStatus.end() || itr->second.uState == SKILL_DELETED)
    {
        return 0;
    }

    uint16 field = itr->second.pos / 2;
    uint8 offset = itr->second.pos & 1;

    int32 result = int32(GetUInt16Value(PLAYER_SKILL_RANK_0 + field, offset));
    result += int32(GetUInt16Value(PLAYER_SKILL_MODIFIER_0 + field, offset));
    result += int32(GetUInt16Value(PLAYER_SKILL_TALENT_0 + field, offset));
    return result < 0 ? 0 : result;
}

/**
 * @brief Gets the total maximum value of a skill including bonuses.
 *
 * @param skill The skill identifier to query.
 * @return The effective maximum skill value.
 */
uint16 Player::GetMaxSkillValue(uint32 skill) const
{
    if (!skill)
    {
        return 0;
    }

    SkillStatusMap::const_iterator itr = mSkillStatus.find(skill);
    if (itr == mSkillStatus.end() || itr->second.uState == SKILL_DELETED)
    {
        return 0;
    }

    uint16 field = itr->second.pos / 2;
    uint8 offset = itr->second.pos & 1;

    int32 result = int32(GetUInt16Value(PLAYER_SKILL_MAX_RANK_0 + field, offset));
    result += int32(GetUInt16Value(PLAYER_SKILL_MODIFIER_0 + field, offset));
    result += int32(GetUInt16Value(PLAYER_SKILL_TALENT_0 + field, offset));
    return result < 0 ? 0 : result;
}

/**
 * @brief Gets the unmodified maximum value of a skill.
 *
 * @param skill The skill identifier to query.
 * @return The stored maximum skill value without bonuses.
 */
uint16 Player::GetPureMaxSkillValue(uint32 skill) const
{
    if (!skill)
    {
        return 0;
    }

    SkillStatusMap::const_iterator itr = mSkillStatus.find(skill);
    if (itr == mSkillStatus.end())
    {
        return 0;
    }

    SkillStatusData const& skillStatus = itr->second;
    if (skillStatus.uState == SKILL_DELETED)
    {
        return 0;
    }

    uint16 field = skillStatus.pos / 2;
    uint8 offset = skillStatus.pos & 1;

    return GetUInt16Value(PLAYER_SKILL_MAX_RANK_0 + field, offset);
}

/**
 * @brief Gets the base value of a skill including permanent bonuses.
 *
 * @param skill The skill identifier to query.
 * @return The base skill value with permanent bonuses applied.
 */
uint16 Player::GetBaseSkillValue(uint32 skill) const
{
    if (!skill)
    {
        return 0;
    }

    SkillStatusMap::const_iterator itr = mSkillStatus.find(skill);
    if (itr == mSkillStatus.end())
    {
        return 0;
    }

    SkillStatusData const& skillStatus = itr->second;
    if (skillStatus.uState == SKILL_DELETED)
    {
        return 0;
    }

    uint16 field = skillStatus.pos / 2;
    uint8 offset = skillStatus.pos & 1;

    int32 result = int32(GetUInt16Value(PLAYER_SKILL_RANK_0 + field, offset));
    result += int32(GetUInt16Value(PLAYER_SKILL_TALENT_0 + field, offset));
    return result < 0 ? 0 : result;
}

/**
 * @brief Gets the raw stored value of a skill without bonuses.
 *
 * @param skill The skill identifier to query.
 * @return The raw stored skill value.
 */
uint16 Player::GetPureSkillValue(uint32 skill) const
{
    if (!skill)
    {
        return 0;
    }

    SkillStatusMap::const_iterator itr = mSkillStatus.find(skill);
    if (itr == mSkillStatus.end())
    {
        return 0;
    }

    SkillStatusData const& skillStatus = itr->second;
    if (skillStatus.uState == SKILL_DELETED)
    {
        return 0;
    }

    uint16 field = skillStatus.pos / 2;
    uint8 offset = skillStatus.pos & 1;

    return GetUInt16Value(PLAYER_SKILL_RANK_0 + field, offset);
}

/**
 * @brief Gets the permanent bonus value applied to a skill.
 *
 * @param skill The skill identifier to query.
 * @return The permanent skill bonus.
 */
int16 Player::GetSkillPermBonusValue(uint32 skill) const
{
    if (!skill)
    {
        return 0;
    }

    SkillStatusMap::const_iterator itr = mSkillStatus.find(skill);
    if (itr == mSkillStatus.end())
    {
        return 0;
    }

    SkillStatusData const& skillStatus = itr->second;
    if (skillStatus.uState == SKILL_DELETED)
    {
        return 0;
    }

    uint16 field = skillStatus.pos / 2;
    uint8 offset = skillStatus.pos & 1;

    return GetUInt16Value(PLAYER_SKILL_TALENT_0 + field, offset);
}

/**
 * @brief Gets the temporary bonus value applied to a skill.
 *
 * @param skill The skill identifier to query.
 * @return The temporary skill bonus.
 */
int16 Player::GetSkillTempBonusValue(uint32 skill) const
{
    if (!skill)
    {
        return 0;
    }

    SkillStatusMap::const_iterator itr = mSkillStatus.find(skill);
    if (itr == mSkillStatus.end())
    {
        return 0;
    }

    SkillStatusData const& skillStatus = itr->second;
    if (skillStatus.uState == SKILL_DELETED)
    {
        return 0;
    }

    uint16 field = skillStatus.pos / 2;
    uint8 offset = skillStatus.pos & 1;

    return GetUInt16Value(PLAYER_SKILL_MODIFIER_0 + field, offset);
}
