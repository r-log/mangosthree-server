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

#include "spells/pipeline/SpellRules.h"

#include "data/dbc/DBCStores.h"
#include "entities/unit/Unit.h"
#include "spells/PeriodicTiming.h"
#include "spells/SpellModMgr.h"
#include "spells/handlers/SpellMgrHandlers.h"
#include "spells/pipeline/Spell.h"
#include "entities/player/PlayerConditions.h"
#include "entities/player/Player.h"
#include "entities/player/quests/QuestStatusMgr.h"
#include "entities/player/interaction/TradeData.h"
#include "entities/unit/UnitAuras.h"

/**
 * @brief The duration the caster's cast haste gives a spell that has a periodic effect and carries
 * SPELL_ATTR_EX5_HASTE_AFFECTS_PERIODIC, as the client computes it: with SPELL_ATTR_EX8_HASTE_AFFECTS_DURATION the
 * duration times the haste, otherwise a whole number of the first periodic effect's hasted periods.
 *
 * @param spellInfo The spell entry.
 * @param caster The unit casting the spell.
 * @param duration The duration after the spell modifiers, in milliseconds.
 * @return The hasted duration; `duration` unchanged for any other spell.
 */
static int32 HastedSpellDuration(SpellEntry const* spellInfo, Unit const* caster, int32 duration)
{
    if (duration <= 0 || !spellInfo->HasAttribute(SPELL_ATTR_EX5_HASTE_AFFECTS_PERIODIC) ||
        spellInfo->HasAttribute(SPELL_ATTR_EX3_NO_DONE_BONUS))
    {
        return duration;
    }

    SpellEffectEntry const* periodic = NULL;
    for (int32 i = 0; i < MAX_EFFECT_INDEX && !periodic; ++i)
    {
        SpellEffectEntry const* effect = spellInfo->GetSpellEffect(SpellEffectIndex(i));
        if (effect && effect->EffectAuraPeriod)
        {
            periodic = effect;
        }
    }
    if (!periodic)
    {
        return duration;
    }

    const float castHaste = caster->GetFloatValue(UNIT_MOD_CAST_HASTE);
    if (castHaste < Spells::kMinCastHaste)
    {
        return duration;
    }
    if (spellInfo->HasAttribute(SPELL_ATTR_EX8_HASTE_AFFECTS_DURATION))
    {
        return Spells::HastedDurationDirect(duration, castHaste);
    }

    int32 period = int32(periodic->EffectAuraPeriod);
    if (SpellModMgr* modOwner = caster->GetSpellMods())
    {
        modOwner->ApplySpellMod(spellInfo->ID, SPELLMOD_ACTIVATION_TIME, period);
    }
    return Spells::HastedDuration(duration, Spells::HastedPeriod(period, castHaste));
}

/**
 * @brief Calculates a spell's duration for a caster before his haste: the combo points and the duration modifiers.
 *
 * @param spellInfo The spell entry.
 * @param caster The unit casting the spell.
 * @return The duration in milliseconds; -1 for a spell that does not run out.
 */
int32 UnhastedSpellDuration(SpellEntry const* spellInfo, Unit const* caster)
{
    Player const* casterPlayer = caster ? caster->ToPlayer() : NULL;
    return UnhastedSpellDuration(spellInfo, caster, casterPlayer ? casterPlayer->GetComboPoints() : 0);
}

/**
 * @brief The same with the combo points given.
 *
 * @param spellInfo The spell entry.
 * @param caster The unit casting the spell.
 * @param comboPoints The combo points the duration is reckoned for.
 * @return The duration in milliseconds; -1 for a spell that does not run out.
 */
int32 UnhastedSpellDuration(SpellEntry const* spellInfo, Unit const* caster, uint32 comboPoints)
{
    int32 duration = GetSpellDuration(spellInfo);

    if (duration != -1 && caster)
    {
        int32 maxduration = GetSpellMaxDuration(spellInfo);

        if (duration != maxduration)
        {
            duration += (maxduration - duration) * int32(comboPoints) / 5;
        }

        if (SpellModMgr* modOwner = caster->GetSpellMods())
        {
            modOwner->ApplySpellMod(spellInfo->ID, SPELLMOD_DURATION, duration);

            if (duration < 0)
            {
                duration = 0;
            }
        }
    }

    return duration;
}

bool DrinksOwnMixture(Unit const& drinker, SpellEntry const& spell)
{
    if (drinker.GetTypeId() != TYPEID_PLAYER || !sSpellMgr.GetSpellElixirMask(spell.ID))
    {
        return false;
    }

    // a flask's or elixir's effect names the recipe that brews it
    for (int i = 0; i < MAX_EFFECT_INDEX; ++i)
    {
        SpellEffectEntry const* effect = spell.GetSpellEffect(SpellEffectIndex(i));
        if (effect && effect->EffectTriggerSpell && static_cast<Player const&>(drinker).HasSpell(effect->EffectTriggerSpell))
        {
            return true;
        }
    }
    return false;
}

/**
 * @brief Calculates the effective spell duration for a caster.
 *
 * The combo points and the duration modifiers apply first (UnhastedSpellDuration); then a spell whose periodic effect
 * the caster's haste shortens lasts a whole number of hasted periods, or a hasted duration for a spell whose duration
 * itself is hasted.
 *
 * @param spellInfo The spell entry.
 * @param caster The unit casting the spell.
 * @return The adjusted duration in milliseconds.
 */
int32 CalculateSpellDuration(SpellEntry const* spellInfo, Unit const* caster)
{
    int32 duration = UnhastedSpellDuration(spellInfo, caster);

    if (duration != -1 && caster)
    {
        duration = HastedSpellDuration(spellInfo, caster, duration);
    }

    if (duration > 0 && caster && DrinksOwnMixture(*caster, *spellInfo))
    {
        duration *= 2;
    }

    return duration;
}

/**
 * @brief Returns the effective cast time of a spell.
 *
 * @param spellInfo The spell entry.
 * @param spell The spell instance, if available.
 * @return The cast time in milliseconds.
 */
uint32 GetSpellCastTime(SpellEntry const* spellInfo, Spell const* spell)
{
    if (!spell)
    {
        return GetSpellCastTime(spellInfo);
    }

    // some triggered spells have data only usable for client
    if (spell->IsTriggeredSpellWithRedundentCastTime())
    {
        return 0;
    }

    // spell targeted to non-trading trade slot item instant at trade success apply
    if (Player* casterPlayer = spell->GetCaster()->ToPlayer())
        if (TradeData* my_trade = casterPlayer->GetTradeData())
            if (Item* nonTrade = my_trade->GetTraderData()->GetItem(TRADE_SLOT_NONTRADED))
                if (nonTrade == spell->m_targets.getItemTarget())
                {
                    return 0;
                }

    uint32 castTime = 0;
    SpellScalingEntry const* spellScalingEntry = spellInfo->GetSpellScaling();
    SpellCastTimesEntry const* spellCastTimeEntry = sSpellCastTimesStore.LookupEntry(spellInfo->CastingTimeIndex);
    // an instant cast time row wins over the scaling row, which still holds the time of the spell it replaces
    if (spellScalingEntry && (!spellCastTimeEntry || spellCastTimeEntry->CastTime > 0) &&
        (spell->GetCaster()->GetTypeId() == TYPEID_PLAYER || spell->GetCaster()->GetObjectGuid().IsPet()))
    {
        uint32 level = spell->GetCaster()->getLevel();
        if (level == 1)
        {
            castTime = uint32(spellScalingEntry->CastTimeMin);
        }
        else if (level < uint32(spellScalingEntry->CastTimeMaxLevel))
            castTime = uint32(spellScalingEntry->CastTimeMin + float(level - 1) *
                (spellScalingEntry->CastTimeMax - spellScalingEntry->CastTimeMin) / (spellScalingEntry->CastTimeMaxLevel - 1));
        else
        {
            castTime = uint32(spellScalingEntry->CastTimeMax);
        }
    }
    else if (spellCastTimeEntry)
    {
        uint32 level = spell->GetCaster()->getLevel();
        if (SpellLevelsEntry const* levelsEntry = spellInfo->GetSpellLevels())
        {
            if (levelsEntry->MaxLevel)
            {
                level = std::min(level, levelsEntry->MaxLevel);
            }
            level = std::max(level, levelsEntry->BaseLevel) - levelsEntry->BaseLevel;
        }

        castTime = Spells::LevelledCastTime(*spellCastTimeEntry, level);
    }
    else
        // not all spells have cast time index and this is all is pasiive abilities
        return 0;

    if (SpellModMgr* modOwner = spell->GetCaster()->GetSpellMods())
    {
        // a -100 percent modifier and a flat cut together take the time below 0 (Elemental Mastery on a Lightning Bolt
        // Shamanism shortens): reckoned unsigned it wrapped to a cast of weeks in the client's cast bar; it is instant
        int32 modified = int32(castTime);
        modOwner->ApplySpellMod(spellInfo->ID, SPELLMOD_CASTING_TIME, modified);
        castTime = modified > 0 ? uint32(modified) : 0;
    }

    if (!spellInfo->HasAttribute(SPELL_ATTR_ABILITY) && !spellInfo->HasAttribute(SPELL_ATTR_TRADESPELL))
    {
        castTime = uint32(castTime * spell->GetCaster()->GetFloatValue(UNIT_MOD_CAST_SPEED));
    }
    else
    {
        if (spell->IsRangedSpell() && !spell->IsAutoRepeat())
        {
            castTime = uint32(castTime * spell->GetCaster()->m_modAttackSpeedPct[RANGED_ATTACK]);
        }
    }

    return (castTime > 0) ? uint32(castTime) : 0;
}

/**
 * @brief Checks whether a spell is allowed in a given location.
 *
 * @param spellInfo The spell entry to validate.
 * @param map_id The current map identifier.
 * @param zone_id The current zone identifier.
 * @param area_id The current area identifier.
 * @param player The player attempting the cast, if any.
 * @return The spell cast failure code, or SPELL_CAST_OK when allowed.
 */
SpellCastResult GetSpellAllowedInLocationError(SpellEntry const* spellInfo, uint32 map_id, uint32 zone_id, uint32 area_id, Player const* player,
                                               SpellAreaConditionCheck const& meetsCondition)
{
    // normal case
    int32 areaGroupId = spellInfo->GetAreaGroupId();
    if (areaGroupId > 0)
    {
        bool found = false;
        AreaGroupEntry const* groupEntry = sAreaGroupStore.LookupEntry(areaGroupId);
        while (groupEntry)
        {
            for (uint32 i = 0; i < 6; ++i)
                if (groupEntry->AreaID[i] == zone_id || groupEntry->AreaID[i] == area_id)
                {
                    found = true;
                }
            if (found || !groupEntry->NextAreaID)
            {
                break;
            }
            // Try search in next group
            groupEntry = sAreaGroupStore.LookupEntry(groupEntry->NextAreaID);
        }

        if (!found)
        {
            return SPELL_FAILED_INCORRECT_AREA;
        }
    }

    // continent limitation (virtual continent), ignore for GM
    if (spellInfo->HasAttribute(SPELL_ATTR_EX4_CAST_ONLY_IN_OUTLAND) && !(player && player->isGameMaster()))
    {
        uint32 v_map = GetVirtualMapForMapAndZone(map_id, zone_id);
        MapEntry const* mapEntry = sMapStore.LookupEntry(v_map);
        if (!mapEntry || mapEntry->ExpansionID < 1 || !mapEntry->IsContinent())
        {
            return SPELL_FAILED_INCORRECT_AREA;
        }
    }

    // raid instance limitation
    if (spellInfo->HasAttribute(SPELL_ATTR_EX6_NOT_IN_RAID_INSTANCE))
    {
        MapEntry const* mapEntry = sMapStore.LookupEntry(map_id);
        if (!mapEntry || mapEntry->IsRaid())
        {
            return SPELL_FAILED_NOT_IN_RAID_INSTANCE;
        }
    }

    // DB base check (if non empty then must fit at least single for allow)
    SpellAreaMapBounds saBounds = sSpellMgr.GetSpellAreaMapBounds(spellInfo->ID);
    if (saBounds.first != saBounds.second)
    {
        for (SpellAreaMap::const_iterator itr = saBounds.first; itr != saBounds.second; ++itr)
        {
            if (IsFitToRequirements(itr->second, player, zone_id, area_id, meetsCondition))
            {
                return SPELL_CAST_OK;
            }
        }
        return SPELL_FAILED_INCORRECT_AREA;
    }

    // bg spell checks

    // do not allow spells to be cast in arenas
    // - with SPELL_ATTR_EX4_NOT_USABLE_IN_ARENA flag
    // - with greater than 10 min CD
    if (spellInfo->HasAttribute(SPELL_ATTR_EX4_NOT_USABLE_IN_ARENA) ||
            (GetSpellRecoveryTime(spellInfo) > 10 * MINUTE * IN_MILLISECONDS && !spellInfo->HasAttribute(SPELL_ATTR_EX4_USABLE_IN_ARENA)))
        if (player && player->InArena())
        {
            return SPELL_FAILED_NOT_IN_ARENA;
        }

    // Spell casted only on battleground
    if (spellInfo->HasAttribute(SPELL_ATTR_EX3_BATTLEGROUND))
        if (!player || !player->InBattleGround())
        {
            return SPELL_FAILED_ONLY_BATTLEGROUNDS;
        }

    SpellAllowedInLocationContext ctx(map_id, player);
    SpellHandlerOutcome<SpellCastResult> outcome = SpellHandlerRegistry::Game().Dispatch<SpellAllowedInLocationSite>(spellInfo->ID, ctx);
    if (outcome.IsReturn())
    {
        return outcome.GetValue();
    }

    return SPELL_CAST_OK;
}

/**
 * @brief Checks whether a player satisfies a spell-area requirement record.
 *
 * @param spellArea The requirement record.
 * @param player The player being evaluated.
 * @param newZone The current zone identifier.
 * @param newArea The current area identifier.
 * @param meetsCondition Whether the player meets a condition.
 * @return true if all requirements are met; otherwise, false.
 */
bool IsFitToRequirements(SpellArea const& spellArea, Player const* player, uint32 newZone, uint32 newArea, SpellAreaConditionCheck const& meetsCondition)
{
    if (spellArea.conditionId)
    {
        if (!player || !meetsCondition(spellArea.conditionId))
        {
            return false;
        }
    }
    else
    {
        if (spellArea.gender != GENDER_NONE)
        {
            // not in expected gender
            if (!player || spellArea.gender != player->getGender())
            {
                return false;
            }
        }

        if (spellArea.raceMask)
        {
            // not in expected race
            if (!player || !(spellArea.raceMask & player->getRaceMask()))
            {
                return false;
            }
        }

        if (spellArea.questStart)
        {
            // not in expected required quest state
            if (!player || ((!spellArea.questStartCanActive || !player->GetQuestStatusMgr().IsActiveQuest(spellArea.questStart)) && !player->GetQuestRewardStatus(spellArea.questStart)))
            {
                return false;
            }
        }

        if (spellArea.questEnd)
        {
            // not in expected forbidden quest state
            if (!player || player->GetQuestRewardStatus(spellArea.questEnd))
            {
                return false;
            }
        }
    }

    if (spellArea.areaId)
    {
        // not in expected zone
        if (newZone != spellArea.areaId && newArea != spellArea.areaId)
        {
            return false;
        }
    }

    if (spellArea.auraSpell)
    {
        // not have expected aura
        if (!player)
        {
            return false;
        }
        if (spellArea.auraSpell > 0)
            // have expected aura
        {
            return player->Auras().HasAura(spellArea.auraSpell);
        }
        else
            // not have expected aura
        {
            return !player->Auras().HasAura(-spellArea.auraSpell);
        }
    }

    return true;
}

/**
 * @brief Applies or removes an area-based spell according to requirements.
 *
 * @param spellArea The requirement record.
 * @param player The player to update.
 * @param newZone The current zone identifier.
 * @param newArea The current area identifier.
 * @param onlyApply true to skip aura removal when requirements fail.
 * @param meetsCondition Whether the player meets a condition.
 */
void ApplyOrRemoveSpellIfCan(SpellArea const& spellArea, Player* player, uint32 newZone, uint32 newArea, bool onlyApply, SpellAreaConditionCheck const& meetsCondition)
{
    MANGOS_ASSERT(player);

    if (IsFitToRequirements(spellArea, player, newZone, newArea, meetsCondition))
    {
        if (spellArea.autocast && !player->Auras().HasAura(spellArea.spellId))
        {
            player->CastSpell(player, spellArea.spellId, true);
        }
    }
    else if (!onlyApply && player->Auras().HasAura(spellArea.spellId))
    {
        player->Auras().RemoveAurasDueToSpell(spellArea.spellId);
    }
}

/**
 * @brief The spell-area condition check for a player: whether it meets a condition.
 */
std::function<bool(uint32 conditionId)> SpellAreaConditionCheckFor(Player const* player)
{
    return [player](uint32 conditionId)
    {
        return IsPlayerMeetToCondition(conditionId, player, player->GetMap(), NULL, CONDITION_FROM_SPELL_AREA);
    };
}

bool Spells::IsPhysicalAttack(uint32 dmgClass, uint32 attributes)
{
    return dmgClass == SPELL_DAMAGE_CLASS_MELEE || dmgClass == SPELL_DAMAGE_CLASS_RANGED ||
           (attributes & (SPELL_ATTR_RANGED | SPELL_ATTR_ABILITY)) != 0;
}

bool Spells::GlobalCooldownHasted(uint32 startRecoveryCategory, bool physicalAttack, int32 modified)
{
    return startRecoveryCategory == kHastedGlobalCooldownCategory && !physicalAttack && modified > 1000;
}

int32 Spells::GlobalCooldown(int32 modified, bool hasteApplies, float castHaste)
{
    if (!hasteApplies)
    {
        return modified;
    }

    const int32 hasted = int32(float(modified) * castHaste);
    if (hasted < 1000)
    {
        return 1000;
    }
    if (hasted > 1500)
    {
        return 1500;
    }
    return hasted;
}

bool Spells::CombatEntryInterrupts(bool nonCombatSpell, bool executingNow)
{
    return nonCombatSpell && !executingNow;
}

bool Spells::ShotTooClose(uint32 rangeFlags, bool player, bool strict, bool inMeleeReach)
{
    return player && strict && inMeleeReach && (rangeFlags & SPELL_RANGE_FLAG_RANGED) != 0;
}

bool Spells::IsForTheLiving(SpellEntry const& spell)
{
    if (spell.HasAttribute(SPELL_ATTR_EX2_UNK0) || IsDeathOnlySpell(&spell))
    {
        return false;
    }
    bool aimsAtAUnit = false;
    for (int i = 0; i < MAX_EFFECT_INDEX; ++i)
    {
        SpellEffectEntry const* effect = spell.GetSpellEffect(SpellEffectIndex(i));
        if (!effect)
        {
            continue;
        }
        switch (effect->Effect)
        {
            case SPELL_EFFECT_RESURRECT:
            case SPELL_EFFECT_SELF_RESURRECT:
            case SPELL_EFFECT_SKINNING:
            case SPELL_EFFECT_RESURRECT_NEW:
                return false;
            default:
                break;
        }
        switch (effect->ImplicitTarget_0)
        {
            case TARGET_CHAIN_DAMAGE:
            case TARGET_SINGLE_FRIEND:
            case TARGET_SINGLE_PARTY:
            case TARGET_CHAIN_HEAL:
            case TARGET_SINGLE_FRIEND_2:
                aimsAtAUnit = true;
                break;
            default:
                break;
        }
    }
    return aimsAtAUnit;
}

bool Spells::NeedsAnEnemy(SpellEntry const& spell)
{
    SpellEffectEntry const* effect = spell.GetSpellEffect(EFFECT_INDEX_0);
    return effect && effect->ImplicitTarget_0 == TARGET_CHAIN_DAMAGE && !IsPositiveSpell(&spell);
}

uint32 Spells::LevelledCastTime(SpellCastTimesEntry const& row, uint32 level)
{
    // reckoned signed: a negative time taken as unsigned is not defined
    int32 const levelled = row.CastTime + row.CastTimePerLevel * int32(level);
    return uint32(std::max(std::max(levelled, row.MinCastTime), int32(0)));
}

bool Spells::EarlierWeaponEffectReckons(SpellEffectEntry const& earlier, SpellEffectEntry const& effect)
{
    auto const hasTargets = [](SpellEffectEntry const& e) { return e.ImplicitTarget_0 != 0 || e.ImplicitTarget_1 != 0; };
    switch (earlier.Effect)
    {
        case SPELL_EFFECT_WEAPON_DAMAGE:
        case SPELL_EFFECT_WEAPON_DAMAGE_NOSCHOOL:
        case SPELL_EFFECT_NORMALIZED_WEAPON_DMG:
        case SPELL_EFFECT_WEAPON_PERCENT_DAMAGE:
            // Multi-Shot (2643): its normalized effect names no target, its percent effect the area
            return hasTargets(earlier) || !hasTargets(effect);
        default:
            return false;
    }
}

uint32 Spells::CappedAreaDamageEffects(SpellEntry const& spell)
{
    uint32 const HOLY_WRATH = 2812;
    uint32 const ANCIENT_FURY = 86704;
    uint32 const NO_TARGET_LIMIT = 255;
    uint32 const limit = spell.GetMaxAffectedTargets();
    if ((limit && limit < NO_TARGET_LIMIT) || spell.ID == HOLY_WRATH || spell.ID == ANCIENT_FURY)
    {
        return 0;
    }

    uint32 mask = 0;
    for (int32 i = 0; i < MAX_EFFECT_INDEX; ++i)
    {
        SpellEffectEntry const* effect = spell.GetSpellEffect(SpellEffectIndex(i));
        if (!effect || effect->EffectChainTargets > 1 ||
                !(IsAreaEffectTarget(Targets(effect->ImplicitTarget_0)) || IsAreaEffectTarget(Targets(effect->ImplicitTarget_1))))
        {
            continue;
        }
        switch (effect->Effect)
        {
            case SPELL_EFFECT_SCHOOL_DAMAGE:
            case SPELL_EFFECT_WEAPON_DAMAGE:
            case SPELL_EFFECT_WEAPON_DAMAGE_NOSCHOOL:
            case SPELL_EFFECT_NORMALIZED_WEAPON_DMG:
            case SPELL_EFFECT_WEAPON_PERCENT_DAMAGE:
                mask |= 1u << i;
                break;
            default:
                break;
        }
    }
    return mask;
}

Spells::CastNotice Spells::CastNoticeFor(SpellEntry const& spell, bool triggered, uint32 const (&effects)[MAX_EFFECT_INDEX])
{
    if (!triggered || spell.SpellVisualID[0] || spell.SpellVisualID[1] || spell.Speed > 0.0f || IsChanneledSpell(&spell))
    {
        return CastNotice::Shown;
    }
    if (!IsPassiveSpell(&spell))
    {
        return CastNotice::HiddenStartAndGo;
    }
    bool instant = false;
    for (uint32 const effect : effects)
    {
        if (effect == SPELL_EFFECT_ENERGIZE || effect == SPELL_EFFECT_SCRIPT_EFFECT)
        {
            instant = true;
        }
        else if (effect)
        {
            return CastNotice::Unannounced;
        }
    }
    return instant ? CastNotice::HiddenGo : CastNotice::Unannounced;
}

Spells::CastNotice Spells::CastNoticeOf(SpellEntry const& spell, bool triggered)
{
    uint32 effects[MAX_EFFECT_INDEX];
    for (int32 i = 0; i < MAX_EFFECT_INDEX; ++i)
    {
        effects[i] = spell.GetSpellEffectIdByIndex(SpellEffectIndex(i));
    }
    return CastNoticeFor(spell, triggered, effects);
}

float Spells::AreaDamageShare(uint32 enemies)
{
    uint32 const FULL_DAMAGE_ENEMIES = 10;
    return enemies > FULL_DAMAGE_ENEMIES ? float(FULL_DAMAGE_ENEMIES) / float(enemies) : 1.0f;
}

int32 Spells::DispelMechanicCount(uint32 spellId, uint32 effIndex, int32 value)
{
    uint32 const empowerWill = 16171;
    return spellId == empowerWill && effIndex == EFFECT_INDEX_1 && value == 0 ? 1 : value;
}

bool Spells::CharmTookAlly(bool charmed, bool charmerFriendly, bool friendlyUncharmed)
{
    return charmed && !charmerFriendly && friendlyUncharmed;
}
