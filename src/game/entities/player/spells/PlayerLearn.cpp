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

#include "entities/player/Player.h"
#include "entities/player/spells/Specializations.h"
#include "data/records/Language.h"
#include "Database/DatabaseEnv.h"
#include "Log/Log.h"
#include "spells/data/SpellMgr.h"
#include "entities/object/UpdateMask.h"
#include "data/world/QuestDef.h"
#include "maps/grid/GridNotifiersImpl.h"
#include "data/world/ObjectMgr.h"
#include "entities/creature/Pet.h"
#include "Utilities/Util.h"
#include "entities/player/achievements/AchievementMgr.h"
#include "data/dbc/DBCStores.h"
#include "data/dbc/DB2Stores.h"
#include "entities/creature/Vehicle.h"
#include "data/world/DisableMgr.h"
#include "entities/player/spells/SkillLevelSpells.h"
#include "entities/player/quests/QuestStatusMgr.h"

#include <cmath>

namespace
{
    /// Whether SkillRaceClassInfo.dbc gives the skill line to a race and class of these masks.
    bool RaceClassHasSkillLine(uint32 raceMask, uint32 classMask, uint32 skillLine)
    {
        SkillRaceClassInfoMapBounds bounds = sSpellMgr.GetSkillRaceClassInfoMapBounds(skillLine);
        for (SkillRaceClassInfoMap::const_iterator itr = bounds.first; itr != bounds.second; ++itr)
        {
            SkillRaceClassInfoEntry const* info = itr->second;
            if ((!info->RaceMask || (info->RaceMask & raceMask)) && (!info->ClassMask || (info->ClassMask & classMask)))
            {
                return true;
            }
        }
        return false;
    }
}

void LearnSkillLevelSpells(Player& player)
{
    uint32 const raceMask = player.getRaceMask();
    uint32 const classMask = player.getClassMask();
    std::vector<uint32> const spells = sSpellMgr.GetSkillLevelSpells().SpellsToLearn(raceMask, classMask, player.getLevel(),
        [raceMask, classMask](uint32 skillLine) { return RaceClassHasSkillLine(raceMask, classMask, skillLine); });

    for (uint32 spellId : spells)
    {
        if (player.HasSpell(spellId))
        {
            continue;
        }

        if (!player.IsInWorld())
        {
            player.addSpell(spellId, true, true, true, false);
        }
        else
        {
            player.learnSpell(spellId, true);
        }
    }
}

/**
 * @brief Resets the player's learned spells and restores default and quest rewards.
 */
void Player::resetSpells()
{
    // not need after this call
    if (HasAtLoginFlag(AT_LOGIN_RESET_SPELLS))
    {
        RemoveAtLoginFlag(AT_LOGIN_RESET_SPELLS, true);
    }

    // make full copy of map (spells removed and marked as deleted at another spell remove
    // and we can't use original map for safe iterative with visit each spell at loop end
    PlayerSpellMap smap = GetSpellMap();

    for (PlayerSpellMap::const_iterator iter = smap.begin(); iter != smap.end(); ++iter)
    {
        removeSpell(iter->first, false, false);              // only iter->first can be accessed, object by iter->second can be deleted already
    }

    learnDefaultSpells();
    learnQuestRewardedSpells();

    // and what comes with the skill lines, which a login or a level up would give back
    std::vector<uint32> skills;
    for (SkillStatusMap::const_iterator itr = mSkillStatus.begin(); itr != mSkillStatus.end(); ++itr)
    {
        if (itr->second.uState != SKILL_DELETED)
        {
            skills.push_back(itr->first);
        }
    }
    for (uint32 skill : skills)
    {
        learnSkillRewardedSpells(skill, GetPureSkillValue(skill));
    }
    LearnSkillLevelSpells(*this);
}

/**
 * @brief Teaches the player's default race and class spells.
 */
void Player::learnDefaultSpells()
{
    // learn default race/class spells
    PlayerInfo const* info = sObjectMgr.GetPlayerInfo(getRace(), getClass());
    for (PlayerCreateInfoSpells::const_iterator itr = info->spell.begin(); itr != info->spell.end(); ++itr)
    {
        uint32 tspell = *itr;
        DEBUG_LOG("PLAYER (Class: %u Race: %u): Adding initial spell, id = %u", uint32(getClass()), uint32(getRace()), tspell);
        if (!IsInWorld())                                   // will send in INITIAL_SPELLS in list anyway at map add
        {
            addSpell(tspell, true, true, true, false);
        }
        else                                                // but send in normal spell in game learn case
        {
            learnSpell(tspell, true);
        }
    }
}

/**
 * @brief Teaches a quest reward spell if the quest grants a learnable spell.
 *
 * @param quest The rewarded quest to inspect.
 */
void Player::learnQuestRewardedSpells(Quest const* quest)
{
    uint32 spell_id = quest->GetRewSpellCast();

    // skip quests without rewarded spell, and those whose spell was a specialization: it stays unlearned
    if (!spell_id || Specializations::IsSpecialization(quest->GetRewSpell()))
    {
        return;
    }

    SpellEntry const* spellInfo = sSpellStore.LookupEntry(spell_id);
    if (!spellInfo)
    {
        return;
    }

    // check learned spells state
    bool found = false;
    for (int i = 0; i < MAX_EFFECT_INDEX; ++i)
    {
        if (SpellEffectEntry const* spellEffect = spellInfo->GetSpellEffect(SpellEffectIndex(i)))
        {
            if (spellEffect->Effect == SPELL_EFFECT_LEARN_SPELL && !HasSpell(spellEffect->EffectTriggerSpell))
            {
                found = true;
                break;
            }
        }
    }

    // skip quests with not teaching spell or already known spell
    if (!found)
    {
        return;
    }

    // prevent learn non first rank unknown profession and second specialization for same profession)
    SpellEffectEntry const* spellEffect = spellInfo->GetSpellEffect(EFFECT_INDEX_0);
    uint32 learned_0 = spellEffect ? spellEffect->EffectTriggerSpell : 0;

    if (sSpellMgr.GetSpellRank(learned_0) > 1 && !HasSpell(learned_0))
    {
        // not have first rank learned (unlearned prof?)
        uint32 first_spell = sSpellMgr.GetFirstSpellInChain(learned_0);
        if (!HasSpell(first_spell))
        {
            return;
        }

        SpellEntry const* learnedInfo = sSpellStore.LookupEntry(learned_0);
        if (!learnedInfo)
        {
            return;
        }

        // specialization
        SpellEffectEntry const* learnedSpellEffect0 = learnedInfo->GetSpellEffect(EFFECT_INDEX_0);
        SpellEffectEntry const* learnedSpellEffect1 = learnedInfo->GetSpellEffect(EFFECT_INDEX_1);
        if (learnedSpellEffect0 && learnedSpellEffect0->Effect == SPELL_EFFECT_TRADE_SKILL && learnedSpellEffect1 && learnedSpellEffect1->Effect == 0)
        {
            // search other specialization for same prof
            for (PlayerSpellMap::const_iterator itr = m_spells.begin(); itr != m_spells.end(); ++itr)
            {
                if (itr->second.state == PLAYERSPELL_REMOVED || itr->first == learned_0)
                {
                    continue;
                }

                SpellEntry const* itrInfo = sSpellStore.LookupEntry(itr->first);
                if (!itrInfo)
                {
                    continue;
                }

                // compare only specializations
                SpellEffectEntry const* itrSpellEffect0 = itrInfo->GetSpellEffect(EFFECT_INDEX_0);
                SpellEffectEntry const* itrSpellEffect1 = itrInfo->GetSpellEffect(EFFECT_INDEX_1);
                if ((itrSpellEffect0 && itrSpellEffect0->Effect != SPELL_EFFECT_TRADE_SKILL) || (itrSpellEffect1 && itrSpellEffect1->Effect != 0))
                {
                    continue;
                }

                // compare same chain spells
                if (sSpellMgr.GetFirstSpellInChain(itr->first) != first_spell)
                {
                    continue;
                }

                // now we have 2 specialization, learn possible only if found is lesser specialization rank
                if (!sSpellMgr.IsHighRankOfSpell(learned_0, itr->first))
                {
                    return;
                }
            }
        }
    }

    CastSpell(this, spell_id, true);
}

/**
 * @brief Reapplies all quest reward spells from previously rewarded quests.
 */
void Player::learnQuestRewardedSpells()
{
    // learn spells received from quest completing
    for (QuestStatusMap::const_iterator itr = m_questStatusMgr->Map().begin(); itr != m_questStatusMgr->Map().end(); ++itr)
    {
        // skip no rewarded quests
        if (!itr->second.m_rewarded)
        {
            continue;
        }

        Quest const* quest = sObjectMgr.GetQuestTemplate(itr->first);
        if (!quest)
        {
            continue;
        }

        learnQuestRewardedSpells(quest);
    }
}

/**
 * @brief Learns or removes spells unlocked by a profession or skill value.
 *
 * @param skill_id The skill line identifier.
 * @param skill_value The current skill value.
 */
void Player::learnSkillRewardedSpells(uint32 skill_id, uint32 skill_value)
{
    uint32 raceMask  = getRaceMask();
    uint32 classMask = getClassMask();
    for (uint32 j = 0; j < sSkillLineAbilityStore.GetNumRows(); ++j)
    {
        SkillLineAbilityEntry const* pAbility = sSkillLineAbilityStore.LookupEntry(j);
        if (!pAbility || pAbility->SkillLine != skill_id || pAbility->AcquireMethod != ABILITY_LEARNED_ON_GET_PROFESSION_SKILL)
        {
            continue;
        }
        // Check race if set
        if (pAbility->RaceMask && !(pAbility->RaceMask & raceMask))
        {
            continue;
        }
        // Check class if set
        if (pAbility->ClassMask && !(pAbility->ClassMask & classMask))
        {
            continue;
        }

        if (sSpellStore.LookupEntry(pAbility->Spell))
        {
            // need unlearn spell
            if (skill_value < pAbility->MinSkillLineRank)
            {
                removeSpell(pAbility->Spell);
            }
            // need learn
            else if (!IsInWorld())
            {
                addSpell(pAbility->Spell, true, true, true, false);
            }
            else
            {
                learnSpell(pAbility->Spell, true);
            }
        }
    }
}
