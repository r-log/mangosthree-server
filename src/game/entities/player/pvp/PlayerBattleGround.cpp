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
#include "data/records/Language.h"
#include "Database/DatabaseEnv.h"
#include "Log/Log.h"
#include "data/hooks/GameConfig.h"
#include "entities/player/world/PlayerWorldNotices.h"
#include "entities/object/UpdateMask.h"
#include "data/world/QuestDef.h"
#include "maps/grid/GridNotifiersImpl.h"
#include "data/world/ObjectMgr.h"
#include "social/groups/Group.h"
#include "entities/creature/Pet.h"
#include "Utilities/Util.h"
#include "pvp/battleground/BattleGround.h"
#include "pvp/battleground/BattleGroundMgr.h"
#include "social/arena/ArenaTeam.h"
#include "social/friends/SocialMgr.h"
#include "entities/player/achievements/AchievementMgr.h"
#include "spells/auras/SpellAuras.h"
#include "data/dbc/DBCStores.h"
#include "data/dbc/DB2Stores.h"
#include "entities/creature/Vehicle.h"
#include "data/world/DisableMgr.h"
#include "data/stores/CharacterCache.h"
#include "entities/player/world/PlayerTaxi.h"

#include <cmath>
/**
 * @brief Teleports the player back to the saved battleground entry point.
 *
 * @return true if the teleport was initiated successfully; otherwise, false.
 */
bool Player::TeleportToBGEntryPoint()
{
    ScheduleDelayedOperation(DELAYED_BG_MOUNT_RESTORE);
    ScheduleDelayedOperation(DELAYED_BG_TAXI_RESTORE);
    return TeleportTo(m_bgData.joinPos);
}

void Player::FillBGWeekendWorldStates(WorldStateList& states)
{
    for (uint32 i = 1; i < sBattlemasterListStore.GetNumRows(); ++i)
    {
        BattlemasterListEntry const* bl = sBattlemasterListStore.LookupEntry(i);
        if (bl && bl->HolidayWorldState)
        {
            if (BattleGroundMgr::IsBGWeekend(BattleGroundTypeId(bl->ID)))
            {
                states.Add(bl->HolidayWorldState, 1);
            }
            else
            {
                states.Add(bl->HolidayWorldState, 0);
            }
        }
    }
}

void Player::LeaveAllArenaTeams(ObjectGuid guid)
{
    // Decoupling D7f: the character cache holds one arena team id per slot (D7c), loaded
    // from the same `arena_team_member` JOIN `arena_team` this used to issue and kept
    // current at ArenaTeam::AddMember / DelMember -- so the teams a character belongs to
    // are read from memory instead of blocking the tick on MySQL.
    //
    // The entry is a snapshot: DelMember below calls sCharacterCache.UpdateArenaTeam, which
    // publishes a NEW entry rather than editing this one, so walking the three slots while
    // they are being cleared is safe by construction.
    CharacterCacheRef cached = sCharacterCache.GetByGuid(guid);
    if (!cached)
    {
        return;
    }

    for (uint8 slot = 0; slot < CHARACTER_CACHE_ARENA_SLOTS; ++slot)
    {
        if (uint32 at_id = cached->arenaTeamId[slot])
            if (ArenaTeam* at = sArenaTeamRegistry.Find(at_id))
            {
                at->DelMember(guid);
            }
    }
}

/**
 * @brief Stores the location used to return the player after leaving a battleground.
 */
void Player::SetBattleGroundEntryPoint()
{
    // Taxi path store
    if (!m_taxi->empty())
    {
        m_bgData.mountSpell  = 0;
        m_bgData.taxiPath[0] = m_taxi->GetTaxiSource();
        m_bgData.taxiPath[1] = m_taxi->GetTaxiDestination();
        // Carried with the two nodes: the port clears the taxi outright, so this is the only
        // place the contract's landing time survives the instance (design 2026-09-22 §2).
        m_bgData.taxiLanding = m_taxi->GetLandingTime();

        // On taxi we don't need check for dungeon
        m_bgData.joinPos = WorldLocation(GetMapId(), Where().X(), Where().Y(), Where().Z(), Where().Facing());
        m_bgData.m_needSave = true;
        return;
    }
    else
    {
        m_bgData.ClearTaxiPath();

        // Mount spell id storing
        if (IsMounted())
        {
            UnitAuras::AuraList const& auras = Auras().GetAurasByType(SPELL_AURA_MOUNTED);
            if (!auras.empty())
            {
                m_bgData.mountSpell = (*auras.begin())->GetId();
            }
        }
        else
        {
            m_bgData.mountSpell = 0;
        }

        // If map is dungeon find linked graveyard
        if (GetMap()->IsDungeon())
        {
            if (const WorldSafeLocsEntry* entry = sObjectMgr.GetClosestGraveYard(Where().X(), Where().Y(), Where().Z(), GetMapId(), GetTeam()))
            {
                m_bgData.joinPos = WorldLocation(entry->Continent, entry->Loc_0, entry->Loc_1, entry->Loc_2, 0.0f);
                m_bgData.m_needSave = true;
                return;
            }
            else
            {
                sLog.outError("SetBattleGroundEntryPoint: Dungeon map %u has no linked graveyard, setting home location as entry point.", GetMapId());
            }
        }
        // If new entry point is not BG or arena set it
        else if (!GetMap()->IsBattleGroundOrArena())
        {
            m_bgData.joinPos = WorldLocation(GetMapId(), Where().X(), Where().Y(), Where().Z(), Where().Facing());
            m_bgData.m_needSave = true;
            return;
        }
    }

    // In error cases use homebind position
    m_bgData.joinPos = WorldLocation(m_homebindMapId, m_homebindX, m_homebindY, m_homebindZ, 0.0f);
    m_bgData.m_needSave = true;
}

/**
 * @brief Removes the player from the battleground and handles deserter penalties.
 *
 * @param teleportToEntryPoint True to teleport the player back to the saved entry point.
 */
void Player::LeaveBattleground(bool teleportToEntryPoint)
{
    if (BattleGround* bg = GetBattleGround())
    {
        bg->RemovePlayerAtLeave(GetObjectGuid(), teleportToEntryPoint, true);

        // call after remove to be sure that player resurrected for correct cast
        if (bg->isBattleGround() && !isGameMaster() && sGameConfig.getConfig(CONFIG_BOOL_BATTLEGROUND_CAST_DESERTER))
        {
            if (bg->GetStatus() == STATUS_IN_PROGRESS || bg->GetStatus() == STATUS_WAIT_JOIN)
            {
                // lets check if player was teleported from BG and schedule delayed Deserter spell cast
                if (IsBeingTeleportedFar())
                {
                    ScheduleDelayedOperation(DELAYED_SPELL_CAST_DESERTER);
                    return;
                }

                CastSpell(this, 26013, true);               // Deserter
            }
        }
    }
}

/**
 * @brief Checks whether the player may currently join a battleground.
 *
 * @return True if the player can join; otherwise, false.
 */
bool Player::CanJoinToBattleground() const
{
    // check Deserter debuff
    if (Auras().GetDummyAura(26013))
    {
        return false;
    }

    return true;
}

bool Player::CanReportAfkDueToLimit()
{
    // a player can complain about 15 people per 5 minutes
    if (m_bgData.bgAfkReportedCount++ >= 15)
    {
        return false;
    }

    return true;
}

/// This player has been blamed to be inactive in a battleground
void Player::ReportedAfkBy(Player* reporter)
{
    BattleGround* bg = GetBattleGround();
    if (!bg || bg != reporter->GetBattleGround() || GetTeam() != reporter->GetTeam())
    {
        return;
    }

    // check if player has 'Idle' or 'Inactive' debuff
    if (m_bgData.bgAfkReporter.find(reporter->GetGUIDLow()) == m_bgData.bgAfkReporter.end() && !Auras().HasAura(43680, EFFECT_INDEX_0) && !Auras().HasAura(43681, EFFECT_INDEX_0) && reporter->CanReportAfkDueToLimit())
    {
        m_bgData.bgAfkReporter.insert(reporter->GetGUIDLow());
        // 3 players have to complain to apply debuff
        if (m_bgData.bgAfkReporter.size() >= 3)
        {
            // cast 'Idle' spell
            CastSpell(this, 43680, true);
            m_bgData.bgAfkReporter.clear();
        }
    }
}

/**
 * @brief Gets the battleground instance the player is currently associated with.
 *
 * @return The active battleground instance, or NULL if none exists.
 */
BattleGround* Player::GetBattleGround() const
{
    if (GetBattleGroundId() == 0)
    {
        return NULL;
    }

    return sBattleGroundMgr.GetBattleGround(GetBattleGroundId(), m_bgData.bgTypeID);
}

bool Player::InArena() const
{
    BattleGround* bg = GetBattleGround();
    if (!bg || !bg->isArena())
    {
        return false;
    }

    return true;
}

/**
 * @brief Checks whether the player's level fits a battleground's allowed range.
 *
 * @param bgTypeId The battleground type to evaluate.
 * @return True if the player's level is within range; otherwise, false.
 */
bool Player::GetBGAccessByLevel(BattleGroundTypeId bgTypeId) const
{
    // get a template bg instead of running one
    BattleGround* bg = sBattleGroundMgr.GetBattleGroundTemplate(bgTypeId);
    if (!bg)
    {
        return false;
    }

    // limit check leel to dbc compatible level range
    uint32 level = getLevel();
    if (level > DEFAULT_MAX_LEVEL)
    {
        level = DEFAULT_MAX_LEVEL;
    }

    if (level < bg->GetMinLevel() || level > bg->GetMaxLevel())
    {
        return false;
    }

    return true;
}

/**
 * @brief Moves the player into a battleground raid group.
 *
 * @param group The battleground raid group.
 * @param subgroup The battleground subgroup index.
 */
void Player::SetBattleGroundRaid(Group* group, int8 subgroup)
{
    // we must move references from m_group to m_originalGroup
    SetOriginalGroup(GetGroup(), GetSubGroup());

    m_group.unlink();
    m_group.link(group, this);
    m_group.setSubGroup((uint8)subgroup);
}

/**
 * @brief Restores the player's original group after leaving a battleground raid.
 */
void Player::RemoveFromBattleGroundRaid()
{
    // remove existing reference
    m_group.unlink();
    if (Group* group = GetOriginalGroup())
    {
        m_group.link(group, this);
        m_group.setSubGroup(GetOriginalSubGroup());
    }
    SetOriginalGroup(NULL);
}

/**
 * @brief Checks whether the player can interact with a battleground object.
 *
 * @return True if the player can use the object; otherwise, false.
 */
bool Player::CanUseBattleGroundObject()
{
    // TODO : some spells gives player ForceReaction to one faction (ReputationMgr::ApplyForceReaction)
    // maybe gameobject code should handle that ForceReaction usage
    // BUG: sometimes when player clicks on flag in AB - client won't send gameobject_use, only gameobject_report_use packet
    return (IsAlive() &&                                    // living
            // the following two are incorrect, because invisible/stealthed players should get visible when they click on flag
            !Auras().HasStealthAura() &&                            // not stealthed
            !Auras().HasInvisibilityAura() &&                       // visible
            !isTotalImmune() &&                             // vulnerable (not immune)
            !Auras().HasAura(SPELL_RECENTLY_DROPPED_FLAG, EFFECT_INDEX_0));
}

void Player::SendPvPRewards()
{
    sPlayerWorldNotices.PvpRewardsShown(*this);
}

void Player::SendRatedBGStats()
{
    sPlayerWorldNotices.RatedBgStatsShown(*this);
}

void Player::SetInArenaTeam(uint32 ArenaTeamId, uint8 slot, ArenaType type)
{
    SetArenaTeamInfoField(slot, ARENA_TEAM_ID, ArenaTeamId);
    SetArenaTeamInfoField(slot, ARENA_TEAM_TYPE, type);
}

bool Player::InBattleGroundQueue() const
{
    for (int i = 0; i < PLAYER_MAX_BATTLEGROUND_QUEUES; ++i)
        if (m_bgBattleGroundQueueID[i].bgQueueTypeId != BATTLEGROUND_QUEUE_NONE)
        {
            return true;
        }
    return false;
}

BattleGroundQueueTypeId Player::GetBattleGroundQueueTypeIdByClientInstance(uint32 instanceId) const
{
    for (int i = 0; i < PLAYER_MAX_BATTLEGROUND_QUEUES; ++i)
        if (m_bgBattleGroundQueueID[i].invitedToInstance == instanceId)
        {
            return m_bgBattleGroundQueueID[i].bgQueueTypeId;
        }
    return BATTLEGROUND_QUEUE_NONE;
}

uint32 Player::GetBattleGroundQueueIndex(BattleGroundQueueTypeId bgQueueTypeId) const
{
    for (int i = 0; i < PLAYER_MAX_BATTLEGROUND_QUEUES; ++i)
        if (m_bgBattleGroundQueueID[i].bgQueueTypeId == bgQueueTypeId)
        {
            return i;
        }
    return PLAYER_MAX_BATTLEGROUND_QUEUES;
}

bool Player::IsInvitedForBattleGroundQueueType(BattleGroundQueueTypeId bgQueueTypeId) const
{
    for (int i = 0; i < PLAYER_MAX_BATTLEGROUND_QUEUES; ++i)
        if (m_bgBattleGroundQueueID[i].bgQueueTypeId == bgQueueTypeId)
        {
            return m_bgBattleGroundQueueID[i].invitedToInstance != 0;
        }
    return false;
}

bool Player::InBattleGroundQueueForBattleGroundQueueType(BattleGroundQueueTypeId bgQueueTypeId) const
{
    return GetBattleGroundQueueIndex(bgQueueTypeId) < PLAYER_MAX_BATTLEGROUND_QUEUES;
}

void Player::SetBattleGroundId(uint32 val, BattleGroundTypeId bgTypeId)
{
    m_bgData.bgInstanceID = val;
    m_bgData.bgTypeID = bgTypeId;
    m_bgData.m_needSave = true;
}

uint32 Player::AddBattleGroundQueueId(BattleGroundQueueTypeId val)
{
    for (int i = 0; i < PLAYER_MAX_BATTLEGROUND_QUEUES; ++i)
    {
        if (m_bgBattleGroundQueueID[i].bgQueueTypeId == BATTLEGROUND_QUEUE_NONE || m_bgBattleGroundQueueID[i].bgQueueTypeId == val)
        {
            m_bgBattleGroundQueueID[i].bgQueueTypeId = val;
            m_bgBattleGroundQueueID[i].invitedToInstance = 0;
            return i;
        }
    }
    return PLAYER_MAX_BATTLEGROUND_QUEUES;
}

bool Player::HasFreeBattleGroundQueueId()
{
    for (int i = 0; i < PLAYER_MAX_BATTLEGROUND_QUEUES; ++i)
        if (m_bgBattleGroundQueueID[i].bgQueueTypeId == BATTLEGROUND_QUEUE_NONE)
        {
            return true;
        }
    return false;
}

void Player::RemoveBattleGroundQueueId(BattleGroundQueueTypeId val)
{
    for (int i = 0; i < PLAYER_MAX_BATTLEGROUND_QUEUES; ++i)
    {
        if (m_bgBattleGroundQueueID[i].bgQueueTypeId == val)
        {
            m_bgBattleGroundQueueID[i].bgQueueTypeId = BATTLEGROUND_QUEUE_NONE;
            m_bgBattleGroundQueueID[i].invitedToInstance = 0;
            return;
        }
    }
}

void Player::SetInviteForBattleGroundQueueType(BattleGroundQueueTypeId bgQueueTypeId, uint32 instanceId)
{
    for (int i = 0; i < PLAYER_MAX_BATTLEGROUND_QUEUES; ++i)
        if (m_bgBattleGroundQueueID[i].bgQueueTypeId == bgQueueTypeId)
        {
            m_bgBattleGroundQueueID[i].invitedToInstance = instanceId;
        }
}

bool Player::IsInvitedForBattleGroundInstance(uint32 instanceId) const
{
    for (int i = 0; i < PLAYER_MAX_BATTLEGROUND_QUEUES; ++i)
        if (m_bgBattleGroundQueueID[i].invitedToInstance == instanceId)
        {
            return true;
        }
    return false;
}

void Player::SetArenaTeamInfoField(uint8 slot, ArenaTeamInfoType type, uint32 value)
{
    SetUInt32Value(PLAYER_FIELD_ARENA_TEAM_INFO_1_1 + (slot * ARENA_TEAM_END) + type, value);
}
