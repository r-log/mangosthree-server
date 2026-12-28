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

/**
 * @file PlayerLearnCommands.cpp
 * @brief Implementation of player skill and spell learning chat commands.
 *
 * This file contains chat command handlers for learning operations including:
 * - Spell learning and unlearning
 * - Skill training
 * - Talent modification
 */

#include "Common/Locales.h"
#include <string>
#include <cstdlib>
#include <vector>
#include "Chat.h"
#include "data/records/Language.h"
#include "spells/data/SpellMgr.h"
#include "entities/player/Player.h"
#include "data/dbc/DBCStores.h"
#include "data/records/Language.h"
#include "data/world/ObjectMgr.h"
#include "entities/creature/Pet.h"
#include "session/WorldSession.h"

namespace
{
    /// Whether a class that has the class skill line `skillLine` (SkillRaceClassInfo.dbc) casts spells of the
    /// spell's own family: what keeps the mounts, companions and pet abilities of those lines out.
    bool IsSpellOfSkillLineClass(SpellEntry const& spell, uint32 skillLine)
    {
        uint32 classMask = 0;
        SkillRaceClassInfoMapBounds bounds = sSpellMgr.GetSkillRaceClassInfoMapBounds(skillLine);
        for (SkillRaceClassInfoMap::const_iterator itr = bounds.first; itr != bounds.second; ++itr)
        {
            classMask |= itr->second->ClassMask;
        }

        for (uint32 classId = 1; classId < MAX_CLASSES; ++classId)
        {
            ChrClassesEntry const* entry = sChrClassesStore.LookupEntry(classId);
            if (entry && (classMask & (1 << (classId - 1))) && entry->SpellClassSet &&
                    entry->SpellClassSet == uint32(spell.GetSpellFamilyName()))
            {
                return true;
            }
        }
        return false;
    }
}

/**
 * @brief Handler for HandleUnLearnCommand command.
 *
 * @param args Command arguments.
 * @returns True if the command executed successfully, false otherwise.
 */
bool ChatHandler::HandleUnLearnCommand(char* args)
{
    if (!*args)
    {
        return false;
    }

    // number or [name] Shift-click form |color|Hspell:spell_id|h[name]|h|r
    uint32 spell_id = ExtractSpellIdFromLink(&args);
    if (!spell_id)
    {
        return false;
    }

    bool allRanks = ExtractLiteralArg(&args, "all") != NULL;
    if (!allRanks && *args)                                 // can be fail also at syntax error
    {
        return false;
    }

    Player* target = getSelectedPlayer();
    if (!target)
    {
        SendSysMessage(LANG_NO_CHAR_SELECTED);
        SetSentErrorMessage(true);
        return false;
    }

    if (allRanks)
    {
        spell_id = sSpellMgr.GetFirstSpellInChain(spell_id);
    }

    if (target->HasSpell(spell_id))
    {
        target->removeSpell(spell_id, false, !allRanks);
    }
    else
    {
        SendSysMessage(LANG_FORGET_SPELL);
    }

    if (GetTalentSpellCost(spell_id))
    {
        target->SendTalentsInfoData(false);
    }
    return true;
}

/**
 * @brief Handler for HandleLearnAllCommand command.
 *
 * @param args Command arguments.
 * @returns True if the command executed successfully, false otherwise.
 */
bool ChatHandler::HandleLearnAllCommand(char* /*args*/)
{
    Player* player = m_session->GetPlayer();

    // every class's spells: those of the class skill lines that a class of the line's own family has
    for (uint32 i = 0; i < sSkillLineAbilityStore.GetNumRows(); ++i)
    {
        SkillLineAbilityEntry const* ability = sSkillLineAbilityStore.LookupEntry(i);
        if (!ability)
        {
            continue;
        }

        SkillLineEntry const* line = sSkillLineStore.LookupEntry(ability->SkillLine);
        SpellEntry const* spellInfo = sSpellStore.LookupEntry(ability->Spell);
        // server-side and triggered spells have no level
        if (!line || line->CategoryID != SKILL_CATEGORY_CLASS || !spellInfo || spellInfo->GetSpellLevel() == 0 ||
                !IsSpellOfSkillLineClass(*spellInfo, ability->SkillLine))
        {
            continue;
        }

        // talents and their ranks are learned below
        if (player->HasSpell(spellInfo->ID) || GetTalentSpellCost(sSpellMgr.GetFirstSpellInChain(spellInfo->ID)) > 0 ||
                !SpellMgr::IsSpellValid(spellInfo, NULL, false))
        {
            continue;
        }

        player->learnSpell(spellInfo->ID, false);
    }

    // every class's talents at their highest rank, and what each tree gives on being chosen
    for (uint32 i = 0; i < sTalentStore.GetNumRows(); ++i)
    {
        TalentEntry const* talentInfo = sTalentStore.LookupEntry(i);
        TalentTabEntry const* tab = talentInfo ? sTalentTabStore.LookupEntry(talentInfo->TabID) : NULL;
        if (!tab || !tab->ClassMask)                        // pet trees have no class
        {
            continue;
        }

        for (int rank = MAX_TALENT_RANK - 1; rank >= 0; --rank)
        {
            SpellEntry const* spellInfo = sSpellStore.LookupEntry(talentInfo->SpellRank[rank]);
            if (spellInfo && SpellMgr::IsSpellValid(spellInfo, NULL, false))
            {
                player->learnSpellHighRank(spellInfo->ID);
                break;
            }
        }
    }

    for (uint32 i = 0; i < sTalentTabStore.GetNumRows(); ++i)
    {
        TalentTabEntry const* tab = sTalentTabStore.LookupEntry(i);
        std::vector<uint32> const* spells = tab && tab->ClassMask ? GetTalentTreePrimarySpells(tab->ID) : NULL;
        for (size_t j = 0; spells && j < spells->size(); ++j)
        {
            if (!player->HasSpell((*spells)[j]) && sSpellStore.LookupEntry((*spells)[j]))
            {
                player->learnSpell((*spells)[j], false);
            }
        }
    }

    SendSysMessage(LANG_COMMAND_LEARN_MANY_SPELLS);

    return true;
}

/**
 * @brief Handler for HandleLearnAllGMCommand command.
 *
 * @param args Command arguments.
 * @returns True if the command executed successfully, false otherwise.
 */
bool ChatHandler::HandleLearnAllGMCommand(char* /*args*/)
{
    static const char* gmSpellList[] =
    {
        "24347",                                            // Become A Fish, No Breath Bar
        "35132",                                            // Visual Boom
        "38488",                                            // Attack 4000-8000 AOE
        "38795",                                            // Attack 2000 AOE + Slow Down 90%
        "15712",                                            // Attack 200
        "1852",                                             // GM Spell Silence
        "31899",                                            // Kill
        "31924",                                            // Kill
        "29878",                                            // Kill My Self
        "26644",                                            // More Kill

        "28550",                                            // Invisible 24
        "23452",                                            // Invisible + Target
        "0"
    };

    uint16 gmSpellIter = 0;
    while (strcmp(gmSpellList[gmSpellIter], "0"))
    {
        uint32 spell = std::strtoul((char*)gmSpellList[gmSpellIter++], NULL, 10);

        SpellEntry const* spellInfo = sSpellStore.LookupEntry(spell);
        if (!spellInfo || !CheckSpellValid(spellInfo))
        {
            PSendSysMessage(LANG_COMMAND_SPELL_BROKEN, spell);
            continue;
        }

        m_session->GetPlayer()->learnSpell(spell, false);
    }

    SendSysMessage(LANG_LEARNING_GM_SKILLS);
    return true;
}

/**
 * @brief Handler for HandleLearnAllMyClassCommand command.
 *
 * @param args Command arguments.
 * @returns True if the command executed successfully, false otherwise.
 */
bool ChatHandler::HandleLearnAllMyClassCommand(char* /*args*/)
{
    HandleLearnAllMySpellsCommand((char*)"");
    HandleLearnAllMyTalentsCommand((char*)"");
    return true;
}

bool ChatHandler::HandleLearnAllMyPetTalentsCommand(char* /*args*/)
{
    Player* player = m_session->GetPlayer();

    Pet* pet = player->GetPet();
    if (!pet)
    {
        SendSysMessage(LANG_NO_PET_FOUND);
        SetSentErrorMessage(true);
        return false;
    }

    CreatureInfo const* ci = pet->GetCreatureInfo();
    if (!ci)
    {
        SendSysMessage(LANG_WRONG_PET_TYPE);
        SetSentErrorMessage(true);
        return false;
    }

    CreatureFamilyEntry const* pet_family = sCreatureFamilyStore.LookupEntry(ci->Family);
    if (!pet_family)
    {
        SendSysMessage(LANG_WRONG_PET_TYPE);
        SetSentErrorMessage(true);
        return false;
    }

    if (pet_family->PetTalentType < 0)                      // not hunter pet
    {
        SendSysMessage(LANG_WRONG_PET_TYPE);
        SetSentErrorMessage(true);
        return false;
    }

    for (uint32 i = 0; i < sTalentStore.GetNumRows(); ++i)
    {
        TalentEntry const* talentInfo = sTalentStore.LookupEntry(i);
        if (!talentInfo)
        {
            continue;
        }

        TalentTabEntry const* talentTabInfo = sTalentTabStore.LookupEntry(talentInfo->TabID);
        if (!talentTabInfo)
        {
            continue;
        }

        // prevent learn talent for different family (cheating)
        if (((1 << pet_family->PetTalentType) & talentTabInfo->PetTalentMask) == 0)
        {
            continue;
        }

        // search highest talent rank
        uint32 spellid = 0;

        for (int rank = MAX_TALENT_RANK - 1; rank >= 0; --rank)
        {
            if (talentInfo->SpellRank[rank] != 0)
            {
                spellid = talentInfo->SpellRank[rank];
                break;
            }
        }

        if (!spellid)                                       // ??? none spells in talent
        {
            continue;
        }

        SpellEntry const* spellInfo = sSpellStore.LookupEntry(spellid);
        if (!spellInfo || !SpellMgr::IsSpellValid(spellInfo, NULL, false))
        {
            continue;
        }

        // learn highest rank of talent and learn all non-talent spell ranks (recursive by tree)
        pet->learnSpellHighRank(spellid);
    }

    player->SendTalentsInfoData(true);

    SendSysMessage(LANG_COMMAND_LEARN_PET_TALENTS);
    return true;
}

/**
 * @brief Handler for HandleLearnAllMySpellsCommand command.
 *
 * @param args Command arguments.
 * @returns True if the command executed successfully, false otherwise.
 */
bool ChatHandler::HandleLearnAllMySpellsCommand(char* /*args*/)
{
    Player* player = m_session->GetPlayer();
    ChrClassesEntry const* clsEntry = sChrClassesStore.LookupEntry(player->getClass());
    if (!clsEntry)
    {
        return true;
    }
    uint32 family = clsEntry->SpellClassSet;

    for (uint32 i = 0; i < sSkillLineAbilityStore.GetNumRows(); ++i)
    {
        SkillLineAbilityEntry const* entry = sSkillLineAbilityStore.LookupEntry(i);
        if (!entry)
        {
            continue;
        }

        SpellEntry const* spellInfo = sSpellStore.LookupEntry(entry->Spell);
        if (!spellInfo)
        {
            continue;
        }

        // skip server-side/triggered spells
        if (spellInfo->GetSpellLevel() == 0)
        {
            continue;
        }

        // skip wrong class/race skills
        if (!player->IsSpellFitByClassAndRace(spellInfo->ID))
        {
            continue;
        }

        // skip other spell families
        if (spellInfo->GetSpellFamilyName() != family)
        {
            continue;
        }

        // skip spells with first rank learned as talent (and all talents then also)
        uint32 first_rank = sSpellMgr.GetFirstSpellInChain(spellInfo->ID);
        if (GetTalentSpellCost(first_rank) > 0)
        {
            continue;
        }

        // skip broken spells
        if (!SpellMgr::IsSpellValid(spellInfo, NULL, false))
        {
            continue;
        }

        player->learnSpell(spellInfo->ID, false);
    }

    SendSysMessage(LANG_COMMAND_LEARN_CLASS_SPELLS);
    return true;
}

/**
 * @brief Handler for HandleLearnAllMyTalentsCommand command.
 *
 * @param args Command arguments.
 * @returns True if the command executed successfully, false otherwise.
 */
bool ChatHandler::HandleLearnAllMyTalentsCommand(char* /*args*/)
{
    Player* player = m_session->GetPlayer();
    uint32 classMask = player->getClassMask();

    for (uint32 i = 0; i < sTalentStore.GetNumRows(); ++i)
    {
        TalentEntry const* talentInfo = sTalentStore.LookupEntry(i);
        if (!talentInfo)
        {
            continue;
        }

        TalentTabEntry const* talentTabInfo = sTalentTabStore.LookupEntry(talentInfo->TabID);
        if (!talentTabInfo)
        {
            continue;
        }

        if ((classMask & talentTabInfo->ClassMask) == 0)
        {
            continue;
        }

        // search highest talent rank
        uint32 spellid = 0;

        for (int rank = MAX_TALENT_RANK - 1; rank >= 0; --rank)
        {
            if (talentInfo->SpellRank[rank] != 0)
            {
                spellid = talentInfo->SpellRank[rank];
                break;
            }
        }

        if (!spellid)                                       // ??? none spells in talent
        {
            continue;
        }

        SpellEntry const* spellInfo = sSpellStore.LookupEntry(spellid);
        if (!spellInfo || !SpellMgr::IsSpellValid(spellInfo, NULL, false))
        {
            continue;
        }

        // learn highest rank of talent and learn all non-talent spell ranks (recursive by tree)
        player->learnSpellHighRank(spellid);
    }

    player->SendTalentsInfoData(false);

    SendSysMessage(LANG_COMMAND_LEARN_CLASS_TALENTS);
    return true;
}

/**
 * @brief Handler for HandleLearnAllLangCommand command.
 *
 * @param args Command arguments.
 * @returns True if the command executed successfully, false otherwise.
 */
bool ChatHandler::HandleLearnAllLangCommand(char* /*args*/)
{
    Player* player = m_session->GetPlayer();

    // skipping UNIVERSAL language (0)
    for (int i = 1; i < LANGUAGES_COUNT; ++i)
    {
        player->learnSpell(lang_description[i].spell_id, false);
    }

    SendSysMessage(LANG_COMMAND_LEARN_ALL_LANG);
    return true;
}

/**
 * @brief Handler for HandleLearnAllDefaultCommand command.
 *
 * @param args Command arguments.
 * @returns True if the command executed successfully, false otherwise.
 */
bool ChatHandler::HandleLearnAllDefaultCommand(char* args)
{
    Player* target;
    if (!ExtractPlayerTarget(&args, &target))
    {
        return false;
    }

    target->learnDefaultSpells();
    target->learnQuestRewardedSpells();

    PSendSysMessage(LANG_COMMAND_LEARN_ALL_DEFAULT_AND_QUEST, GetNameLink(target).c_str());
    return true;
}

/**
 * @brief Handler for HandleLearnCommand command.
 *
 * @param args Command arguments.
 * @returns True if the command executed successfully, false otherwise.
 */
bool ChatHandler::HandleLearnCommand(char* args)
{
    Player* player = m_session->GetPlayer();
    Player* targetPlayer = getSelectedPlayer();

    if (!targetPlayer)
    {
        SendSysMessage(LANG_PLAYER_NOT_FOUND);
        SetSentErrorMessage(true);
        return false;
    }

    // number or [name] Shift-click form |color|Hspell:spell_id|h[name]|h|r or Htalent form
    uint32 spell = ExtractSpellIdFromLink(&args);
    if (!spell || !sSpellStore.LookupEntry(spell))
    {
        return false;
    }

    bool allRanks = ExtractLiteralArg(&args, "all") != NULL;
    if (!allRanks && *args)                                 // can be fail also at syntax error
    {
        return false;
    }

    SpellEntry const* spellInfo = sSpellStore.LookupEntry(spell);
    if (!spellInfo || !CheckSpellValid(spellInfo))
    {
        PSendSysMessage(LANG_COMMAND_SPELL_BROKEN, spell);
        SetSentErrorMessage(true);
        return false;
    }

    if (!allRanks && targetPlayer->HasSpell(spell))
    {
        if (targetPlayer == player)
        {
            SendSysMessage(LANG_YOU_KNOWN_SPELL);
        }
        else
        {
            PSendSysMessage(LANG_TARGET_KNOWN_SPELL, GetNameLink(targetPlayer).c_str());
        }
        SetSentErrorMessage(true);
        return false;
    }

    if (allRanks)
    {
        targetPlayer->learnSpellHighRank(spell);
    }
    else
    {
        targetPlayer->learnSpell(spell, false);
    }

    uint32 first_spell = sSpellMgr.GetFirstSpellInChain(spell);
    if (GetTalentSpellCost(first_spell))
    {
        targetPlayer->SendTalentsInfoData(false);
    }
    return true;
}

/**
 * @brief Teaches all recipes tied to a profession or skill line.
 *
 * @param player The player learning the recipes.
 * @param skill_id The skill line identifier to scan.
 */
void ChatHandler::HandleLearnSkillRecipesHelper(Player* player, uint32 skill_id)
{
    uint32 classmask = player->getClassMask();

    for (uint32 j = 0; j < sSkillLineAbilityStore.GetNumRows(); ++j)
    {
        SkillLineAbilityEntry const* skillLine = sSkillLineAbilityStore.LookupEntry(j);
        if (!skillLine)
        {
            continue;
        }

        // wrong skill
        if (skillLine->SkillLine != skill_id)
        {
            continue;
        }

        // not high rank
        if (skillLine->SupercededBySpell)
        {
            continue;
        }

        // skip racial skills
        if (skillLine->RaceMask != 0)
        {
            continue;
        }

        // skip wrong class skills
        if (skillLine->ClassMask && (skillLine->ClassMask & classmask) == 0)
        {
            continue;
        }

        SpellEntry const* spellInfo = sSpellStore.LookupEntry(skillLine->Spell);
        if (!spellInfo || !SpellMgr::IsSpellValid(spellInfo, NULL, false))
        {
            continue;
        }

        player->learnSpell(skillLine->Spell, false);
    }
}

/**
 * @brief Handler for HandleLearnAllCraftsCommand command.
 *
 * @param args Command arguments.
 * @returns True if the command executed successfully, false otherwise.
 */
bool ChatHandler::HandleLearnAllCraftsCommand(char* /*args*/)
{
    for (uint32 i = 0; i < sSkillLineStore.GetNumRows(); ++i)
    {
        SkillLineEntry const* skillInfo = sSkillLineStore.LookupEntry(i);
        if (!skillInfo)
        {
            continue;
        }

        if ((skillInfo->CategoryID == SKILL_CATEGORY_PROFESSION || skillInfo->CategoryID == SKILL_CATEGORY_SECONDARY) &&
                skillInfo->CanLink)                         // only prof. with recipes have
        {
            HandleLearnSkillRecipesHelper(m_session->GetPlayer(), skillInfo->ID);
        }
    }

    SendSysMessage(LANG_COMMAND_LEARN_ALL_CRAFT);
    return true;
}

/**
 * @brief Handler for HandleLearnAllRecipesCommand command.
 *
 * @param args Command arguments.
 * @returns True if the command executed successfully, false otherwise.
 */
bool ChatHandler::HandleLearnAllRecipesCommand(char* args)
{
    //  Learns all recipes of specified profession and sets skill to max
    //  Example: .learn all_recipes enchanting

    Player* target = getSelectedPlayer();
    if (!target)
    {
        SendSysMessage(LANG_PLAYER_NOT_FOUND);
        return false;
    }

    if (!*args)
    {
        return false;
    }

    std::wstring wnamepart;

    if (!Utf8toWStr(args, wnamepart))
    {
        return false;
    }

    // converting string that we try to find to lower case
    wstrToLower(wnamepart);

    std::string name;

    SkillLineEntry const* targetSkillInfo = NULL;
    for (uint32 i = 1; i < sSkillLineStore.GetNumRows(); ++i)
    {
        SkillLineEntry const* skillInfo = sSkillLineStore.LookupEntry(i);
        if (!skillInfo)
        {
            continue;
        }

        if ((skillInfo->CategoryID != SKILL_CATEGORY_PROFESSION &&
                skillInfo->CategoryID != SKILL_CATEGORY_SECONDARY) ||
                !skillInfo->CanLink)                        // only prof with recipes have set
        {
            continue;
        }

        int loc = GetSessionDbcLocale();
        name = skillInfo->DisplayName_lang[loc];
        if (name.empty())
        {
            continue;
        }

        if (!Utf8FitTo(name, wnamepart))
        {
            loc = 0;
            for (; loc < MAX_LOCALE; ++loc)
            {
                if (loc == GetSessionDbcLocale())
                {
                    continue;
                }

                name = skillInfo->DisplayName_lang[loc];
                if (name.empty())
                {
                    continue;
                }

                if (Utf8FitTo(name, wnamepart))
                {
                    break;
                }
            }
        }

        if (loc < MAX_LOCALE)
        {
            targetSkillInfo = skillInfo;
            break;
        }
    }

    if (!targetSkillInfo)
    {
        return false;
    }

    HandleLearnSkillRecipesHelper(target, targetSkillInfo->ID);

    uint16 maxLevel = target->GetPureMaxSkillValue(targetSkillInfo->ID);
    target->SetSkill(targetSkillInfo->ID, maxLevel, maxLevel);
    PSendSysMessage(LANG_COMMAND_LEARN_ALL_RECIPES, name.c_str());
    return true;
}
