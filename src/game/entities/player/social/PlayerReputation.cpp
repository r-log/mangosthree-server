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
#include "entities/player/social/Championing.h"
#include "data/records/Language.h"
#include "Database/DatabaseEnv.h"
#include "Log/Log.h"
#include "data/hooks/GameConfig.h"
#include "entities/object/UpdateMask.h"
#include "data/world/QuestDef.h"
#include "maps/grid/GridNotifiers.h"
#include "data/world/ObjectMgr.h"
#include "combat/Formulas.h"
#include "entities/creature/Pet.h"
#include "Utilities/Util.h"
#include "entities/player/achievements/AchievementMgr.h"
#include "data/dbc/DBCStores.h"
#include "data/dbc/DB2Stores.h"
#include "entities/creature/Vehicle.h"
#include "data/world/DisableMgr.h"
#include "persistence/characters/social/ReputationRepository.h"
#include "maps/Map.h"
#include "data/stores/InstanceTemplateStore.h"
#include "entities/player/ClientCallbacks.h"
#include "entities/player/inventory/InventoryMgr.h"
#include "entities/player/PlayerSession.h"
#include "spells/data/SpellAuraDefines.h"
#include "entities/unit/UnitAuras.h"

#include <cmath>

namespace
{
    /// Decoupling D4k: what the reputation manager's visible and at-war changes need from this
    /// character -- the session's loading flag, read at each notice decision as
    /// ReputationMgr::SendVisible/SendAtWar read GetSession()->PlayerLoading(), and the two client
    /// callbacks the session installed.
    ReputationMgr::FlagNotify ReputationNotify(Player const* player, ClientCallbacks const& client)
    {
        ReputationMgr::FlagNotify notify;
        notify.playerLoading = [player]()
        {
            return player->GetSession()->PlayerLoading();
        };
        notify.visible = client.factionVisible;
        notify.atWar = client.factionAtWar;
        return notify;
    }

    /// The two lookups a change reads beyond the manager, with the old calls: the spillover
    /// template (the object manager's, from the world database) and the faction's team list (the
    /// DBC stores').
    ReputationMgr::ChangeInputs ReputationInputs()
    {
        ReputationMgr::ChangeInputs inputs;
        inputs.spilloverTemplate = [](uint32 factionId)
        {
            return sObjectMgr.GetRepSpilloverTemplate(factionId);
        };
        inputs.teamList = [](uint32 factionId)
        {
            return GetFactionTeamList(factionId);
        };
        return inputs;
    }

    /// What a change writes to this character: the visible and at-war notices (ReputationNotify)
    /// and the standings, both to the client callbacks the session installed, the quest check for
    /// a changed faction (ReputationChanged), and the achievement criteria updates (the
    /// character's AchievementMgr, with the manager's type and faction id).
    ReputationMgr::ChangeSinks ReputationSinks(Player* player, ClientCallbacks const& client)
    {
        ReputationMgr::ChangeSinks sinks;
        sinks.notify = ReputationNotify(player, client);
        sinks.standing = client.factionStanding;
        sinks.reputationChanged = [player](FactionEntry const* factionEntry)
        {
            player->ReputationChanged(factionEntry);
        };
        sinks.updateAchievement = [player](AchievementCriteriaTypes type, uint32 miscValue1)
        {
            player->GetAchievementMgr().UpdateAchievementCriteria(type, miscValue1);
        };
        return sinks;
    }
}

/**
 * @brief Sets the standing with a faction (absolute), spillover included.
 *
 * @param factionEntry The faction.
 * @param standing The new standing, base reputation included.
 */
void Player::SetReputation(FactionEntry const* factionEntry, int32 standing)
{
    m_reputationMgr->SetReputation(factionEntry, standing, ReputationInputs(), ReputationSinks(this, *m_clientSinks));
}

/**
 * @brief Modifies (adds to) the standing with a faction, spillover included.
 *
 * @param factionEntry The faction.
 * @param standing The change.
 */
void Player::ModifyReputation(FactionEntry const* factionEntry, int32 standing)
{
    m_reputationMgr->ModifyReputation(factionEntry, standing, ReputationInputs(), ReputationSinks(this, *m_clientSinks));
}

/**
 * @brief Makes the faction of a faction template visible in the reputation list.
 *
 * @param factionTemplateEntry The faction template.
 */
void Player::SetFactionVisible(FactionTemplateEntry const* factionTemplateEntry)
{
    m_reputationMgr->SetVisible(factionTemplateEntry, ReputationNotify(this, *m_clientSinks));
}

/**
 * @brief Makes a faction visible in the reputation list.
 *
 * @param factionEntry The faction.
 */
void Player::SetFactionVisible(FactionEntry const* factionEntry)
{
    m_reputationMgr->SetVisible(factionEntry, ReputationNotify(this, *m_clientSinks));
}

/**
 * @brief Declares or calls off war with a faction (CMSG_SET_FACTION_ATWAR).
 *
 * @param repListID The faction's reputation list id.
 * @param on true to declare war; false to call it off.
 */
void Player::SetFactionAtWar(RepListID repListID, bool on)
{
    m_reputationMgr->SetAtWar(repListID, on, ReputationNotify(this, *m_clientSinks));
}

/**
 * @brief Builds the reputation list, then loads the saved rows over it, a row at a time.
 *
 * @param rows The login holder's reputation rows (faction, standing, flags); for none the list is
 *             built and nothing else happens.
 */
void Player::_LoadReputations(std::vector<ReputationRow> const& rows)
{
    // Set initial reputations (so everything is nifty before DB data load)
    m_reputationMgr->Initialize();

    if (!rows.empty())
    {
        ReputationMgr::FlagNotify notify = ReputationNotify(this, *m_clientSinks);
        for (ReputationRow const& row : rows)
        {
            m_reputationMgr->LoadRow(row, notify);
        }

    }
}

/**
 * @brief Gets the player's current reputation rank with a faction.
 *
 * @param faction The faction identifier to query.
 * @return The current reputation rank.
 */
ReputationRank Player::GetReputationRank(uint32 faction) const
{
    FactionEntry const* factionEntry = sFactionStore.LookupEntry(faction);
    return GetReputationMgr().GetRank(factionEntry);
}

// Calculate total reputation percent player gain with quest/creature level
int32 Player::CalculateReputationGain(ReputationSource source, int32 rep, int32 faction, uint32 creatureOrQuestLevel, bool noAuraBonus)
{
    float percent = 100.0f;

    float repMod = noAuraBonus ? 0.0f : (float)Auras().GetTotalAuraModifier(SPELL_AURA_MOD_REPUTATION_GAIN);

    // faction specific auras only seem to apply to kills
    if (source == REPUTATION_SOURCE_KILL)
    {
        repMod += Auras().GetTotalAuraModifierByMiscValue(SPELL_AURA_MOD_FACTION_REPUTATION_GAIN, faction);
    }

    percent += rep > 0 ? repMod : -repMod;

    float rate;
    switch (source)
    {
        case REPUTATION_SOURCE_KILL:
            rate = sGameConfig.getConfig(CONFIG_FLOAT_RATE_REPUTATION_LOWLEVEL_KILL);
            break;
        case REPUTATION_SOURCE_QUEST:
            rate = sGameConfig.getConfig(CONFIG_FLOAT_RATE_REPUTATION_LOWLEVEL_QUEST);
            break;
        case REPUTATION_SOURCE_SPELL:
        default:
            rate = 1.0f;
            break;
    }

    if (rate != 1.0f && creatureOrQuestLevel <= MaNGOS::XP::GetGrayLevel(getLevel()))
    {
        percent *= rate;
    }

    if (percent <= 0.0f)
    {
        return 0;
    }

    // Multiply result with the faction specific rate
    if (const RepRewardRate* repData = sObjectMgr.GetRepRewardRate(faction))
    {
        float repRate = 0.0f;
        switch (source)
        {
            case REPUTATION_SOURCE_KILL:
                repRate = repData->creature_rate;
                break;
            case REPUTATION_SOURCE_QUEST:
                repRate = repData->quest_rate;
                break;
            case REPUTATION_SOURCE_SPELL:
                repRate = repData->spell_rate;
                break;
        }

        // for custom, a rate of 0.0 will totally disable reputation gain for this faction/type
        if (repRate <= 0.0f)
        {
            return 0;
        }

        percent *= repRate;
    }

    return int32(sGameConfig.getConfig(CONFIG_FLOAT_RATE_REPUTATION_GAIN) * rep * percent / 100.0f);
}

// Calculates how many reputation points player gains in victim's enemy factions
void Player::RewardReputation(Unit* pVictim, float rate)
{
    Creature* victimCreature = pVictim ? pVictim->ToCreature() : NULL;
    if (!victimCreature)
    {
        return;
    }

    // used current difficulty creature entry instead normal version (GetEntry())
    ReputationOnKillEntry const* Rep = sObjectMgr.GetReputationOnKillEntry(victimCreature->GetCreatureInfo()->Entry);

    if (!Rep)
    {
        return;
    }

    uint32 repFaction1 = Rep->repfaction1;
    uint32 repFaction2 = Rep->repfaction2;

    // Championing: aura 57818 is common to every tabard that champions. A capital city tabard counts in every
    // five-man dungeon; in an Outland one it adds the city to the dungeon's own factions instead of replacing them.
    uint32 addedFaction = 0;
    if (pVictim->GetMap()->IsNonRaidDungeon() && Auras().HasAura(57818))
    {
        MapEntry const* storedMap = sMapStore.LookupEntry(GetMapId());
        InstanceTemplate const* instance = ObjectMgr::GetInstanceTemplate(GetMapId());
        uint32 champion = 0;
        for (Championing::Capital const& capital : Championing::CAPITALS)
        {
            if (Auras().HasAura(capital.spell))
            {
                champion = capital.faction;
            }
        }

        if (champion && storedMap && storedMap->Expansion() == EXPANSION_TBC)
        {
            addedFaction = champion;
            champion = 0;
        }
        else if (!champion && storedMap && instance)
        {
            Item const* pItem = m_inventoryMgr->GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_TABARD);
            ItemPrototype const* pProto = pItem ? pItem->GetProto() : NULL;
            if (pProto && Championing::FactionTabardCounts(pProto->ItemLevel, storedMap->Expansion() == EXPANSION_WOTLK,
                    instance->levelMin, !GetMap()->IsRegularDifficulty(), pVictim->getLevel()))
            {
                champion = pProto->RequiredReputationFaction;
            }
        }

        if (champion)
        {
            repFaction1 = champion;
            repFaction2 = Rep->team_dependent ? champion : 0;
        }
    }

    if (repFaction1 && (!Rep->team_dependent || GetTeam() == ALLIANCE))
    {
        int32 donerep1 = CalculateReputationGain(REPUTATION_SOURCE_KILL, Rep->repvalue1, repFaction1, pVictim->getLevel());
        donerep1 = int32(donerep1 * rate);
        FactionEntry const* factionEntry1 = sFactionStore.LookupEntry(repFaction1);
        uint32 current_reputation_rank1 = GetReputationMgr().GetRank(factionEntry1);
        if (factionEntry1 && current_reputation_rank1 <= Rep->reputation_max_cap1)
        {
            ModifyReputation(factionEntry1, donerep1);
        }

        // Wiki: Team factions value divided by 2
        if (factionEntry1 && Rep->is_teamaward1)
        {
            FactionEntry const* team1_factionEntry = sFactionStore.LookupEntry(factionEntry1->ParentFactionID);
            if (team1_factionEntry)
            {
                ModifyReputation(team1_factionEntry, donerep1 / 2);
            }
        }
    }

    if (repFaction2 && (!Rep->team_dependent || GetTeam() == HORDE))
    {
        int32 donerep2 = CalculateReputationGain(REPUTATION_SOURCE_KILL, Rep->repvalue2, repFaction2, pVictim->getLevel());
        donerep2 = int32(donerep2 * rate);
        FactionEntry const* factionEntry2 = sFactionStore.LookupEntry(repFaction2);
        uint32 current_reputation_rank2 = GetReputationMgr().GetRank(factionEntry2);
        if (factionEntry2 && current_reputation_rank2 <= Rep->reputation_max_cap2)
        {
            ModifyReputation(factionEntry2, donerep2);
        }

        // Wiki: Team factions value divided by 2
        if (factionEntry2 && Rep->is_teamaward2)
        {
            FactionEntry const* team2_factionEntry = sFactionStore.LookupEntry(factionEntry2->ParentFactionID);
            if (team2_factionEntry)
            {
                ModifyReputation(team2_factionEntry, donerep2 / 2);
            }
        }
    }

    if (addedFaction)
    {
        bool const horde = Rep->team_dependent && GetTeam() == HORDE;
        FactionEntry const* added = sFactionStore.LookupEntry(addedFaction);
        if (added && uint32(GetReputationMgr().GetRank(added)) <= (horde ? Rep->reputation_max_cap2 : Rep->reputation_max_cap1))
        {
            ModifyReputation(added, int32(CalculateReputationGain(REPUTATION_SOURCE_KILL,
                horde ? Rep->repvalue2 : Rep->repvalue1, addedFaction, pVictim->getLevel()) * rate));
        }
    }
}

// Calculate how many reputation points player gain with the quest
void Player::RewardReputation(Quest const* pQuest)
{
    // quest reputation reward/loss
    for (int i = 0; i < QUEST_REPUTATIONS_COUNT; ++i)
    {
        if (!pQuest->RewRepFaction[i])
        {
            continue;
        }

        // No diplomacy mod are applied to the final value (flat). Note the formula (finalValue = DBvalue/100)
        if (pQuest->RewRepValue[i])
        {
            int32 rep = CalculateReputationGain(REPUTATION_SOURCE_QUEST, pQuest->RewRepValue[i] / 100, pQuest->RewRepFaction[i], GetQuestLevelForPlayer(pQuest), true);

            if (FactionEntry const* factionEntry = sFactionStore.LookupEntry(pQuest->RewRepFaction[i]))
            {
                ModifyReputation(factionEntry, rep);
            }
        }
        else
        {
            uint32 row = ((pQuest->RewRepValueId[i] < 0) ? 1 : 0) + 1;
            uint32 field = abs(pQuest->RewRepValueId[i]);

            if (const QuestFactionRewardEntry* pRow = sQuestFactionRewardStore.LookupEntry(row))
            {
                int32 repPoints = pRow->Difficulty[field];

                if (!repPoints)
                {
                    continue;
                }

                repPoints = CalculateReputationGain(REPUTATION_SOURCE_QUEST, repPoints, pQuest->RewRepFaction[i], GetQuestLevelForPlayer(pQuest));

                if (const FactionEntry* factionEntry = sFactionStore.LookupEntry(pQuest->RewRepFaction[i]))
                {
                    ModifyReputation(factionEntry, repPoints);
                }
            }
        }
    }

    // TODO: implement reputation spillover
}

void Player::SendForceReactions()
{
    m_reputationMgr->SendForceReactions(m_clientSinks->forcedReactions);
}

void Player::SendInitialReputations()
{
    m_reputationMgr->SendInitialReputations(m_clientSinks->initialReputations);
}
