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

#include "Utilities/Errors.h"
#include <vector>
#include "entities/player/Player.h"
#include "data/records/Language.h"
#include "Database/DatabaseEnv.h"
#include "Log/Log.h"
#include "data/hooks/GameConfig.h"
#include "entities/object/UpdateMask.h"
#include "data/world/QuestDef.h"
#include "maps/grid/GridNotifiersImpl.h"
#include "data/world/ObjectMgr.h"
#include "social/groups/Group.h"
#include "social/lfg/LFGBootLogic.h"
#include "social/lfg/LFGMgr.h"
#include "entities/creature/Pet.h"
#include "Utilities/Util.h"
#include "social/friends/SocialMgr.h"
#include "entities/player/achievements/AchievementMgr.h"
#include "data/dbc/DBCStores.h"
#include "data/dbc/DB2Stores.h"
#include "entities/creature/Vehicle.h"
#include "data/world/DisableMgr.h"

#include <cmath>
/**
 * @brief Checks whether this player and another player are in the same subgroup.
 *
 * @param p The other player to compare.
 * @return True if both players share the same group context; otherwise, false.
 */
bool Player::IsInSameGroupWith(Player const* p) const
{
    return (p == this || (GetGroup() != NULL &&
                          GetGroup()->SameSubGroup(this, p)));
}

///- If the player is invited, remove him. If the group if then only 1 person, disband the group.
/// \todo Shouldn't we also check if there is no other invitees before disbanding the group?
void Player::UninviteFromGroup()
{
    Group* group = GetGroupInvite();
    if (!group)
    {
        return;
    }

    group->RemoveInvite(this);

    if (group->GetMembersCount() <= 1)                      // group has just 1 member => disband
    {
        if (group->IsCreated())
        {
            group->Disband(true);
            sGroupRegistry.Remove(group);
        }
        else
        {
            group->RemoveAllInvites();
        }

        delete group;
    }
}

/**
 * @brief Removes a member from a group, or starts a vote kick in an LFD group.
 *
 * @param group The group to remove the member from.
 * @param guid The GUID of the member to remove.
 * @param kicker The GUID of the player requesting the removal; equal to \c guid
 *   for a voluntary leave.
 * @param reason The vote-kick reason; empty for a voluntary leave.
 */
void Player::RemoveFromGroup(Group* group, ObjectGuid guid, ObjectGuid kicker,
                             std::string reason)
{
    if (group)
    {
        if (group->isLFGGroup() && LFGBootLogic::ShouldVoteKick(
            guid.GetRawValue(), kicker.GetRawValue()))
        {
            sLFGMgr.AttemptToKickPlayer(group, guid, kicker, reason);
        }
        else if (group->RemoveMember(guid, 0) <= 1)
        {
            // group->Disband(); already disbanded in RemoveMember
            sGroupRegistry.Remove(group);
            delete group;
            // RemoveMember sets the player's group pointer to NULL
        }
    }
}

/**
 * @brief Assigns the player to a group and subgroup.
 *
 * @param group The group to join, or NULL to clear membership.
 * @param subgroup The subgroup index when joining a group.
 */
void Player::SetGroup(Group* group, int8 subgroup)
{
    if (group == NULL)
    {
        m_group.unlink();
    }
    else
    {
        // never use SetGroup without a subgroup unless you specify NULL for group
        MANGOS_ASSERT(subgroup >= 0);
        m_group.link(group, this);
        m_group.setSubGroup((uint8)subgroup);
    }
}

/**
 * @brief Flushes pending group update data to out-of-range group members.
 */
void Player::SendUpdateToOutOfRangeGroupMembers()
{
    if (m_groupUpdateMask == GROUP_UPDATE_FLAG_NONE)
    {
        return;
    }
    if (Group* group = GetGroup())
    {
        group->UpdatePlayerOutOfRange(this);
    }

    m_groupUpdateMask = GROUP_UPDATE_FLAG_NONE;
    m_auraUpdateMask = 0;
    if (Pet* pet = GetPet())
    {
        pet->ResetAuraUpdateMask();
    }
}

/**
 * @brief Checks whether the player is allowed to uninvite someone from the group.
 *
 * @param guidMember The member being targeted; not read by either branch
 *   today (the LFG gate is group-wide, and the non-LFG gate never grew
 *   TrinityCore's "can't kick the leader" check -- see the spec's cut line).
 *   Kept in the signature for interface/TC parity and so a future check can
 *   use it without another signature change.
 * @return The party result code describing whether uninvite is allowed.
 */
PartyResult Player::CanUninviteFromGroup(ObjectGuid /*guidMember*/) const
{
    const Group* grp = GetGroup();
    if (!grp)
    {
        return ERR_NOT_IN_GROUP;
    }

    if (grp->isLFGGroup())
    {
        ObjectGuid const groupGuid = grp->GetObjectGuid();

        if (sLFGMgr.GetKicksLeft(groupGuid) == 0)
        {
            return ERR_PARTY_LFG_BOOT_LIMIT;
        }

        if (sLFGMgr.IsBootVoteActive(groupGuid))
        {
            return ERR_PARTY_LFG_BOOT_IN_PROGRESS;
        }

        if (grp->GetMembersCount() <= LFGBootLogic::RequiredVotes(grp->isLFRGroup()))
        {
            return ERR_PARTY_LFG_BOOT_TOO_FEW_PLAYERS;
        }

        if (sLFGMgr.GetGroupLfgState(groupGuid) == LFG_STATE_FINISHED_DUNGEON)
        {
            return ERR_PARTY_LFG_BOOT_DUNGEON_COMPLETE;
        }

        // ERR_PARTY_LFG_BOOT_LOOT_ROLLS (29): no cheap isRollLootActive()
        // equivalent exists in this tree yet (OQ-8.5) -- gate point named,
        // not filled.

        for (GroupReference const* itr = grp->GetFirstMember(); itr != NULL; itr = itr->next())
        {
            Player* pMember = itr->getSource();
            if (pMember && pMember->Where().ShareFrame(Where()) && pMember->IsInCombat())
            {
                return ERR_PARTY_LFG_BOOT_IN_COMBAT;
            }
        }
    }
    else
    {
        if (!grp->IsLeader(GetObjectGuid()) && !grp->IsAssistant(GetObjectGuid()))
        {
            return ERR_NOT_LEADER;
        }

        if (InBattleGround())
        {
            return ERR_INVITE_RESTRICTED;
        }
    }

    return ERR_PARTY_RESULT_OK;
}

void Player::UpdateGroupLeaderFlag(const bool remove /*= false*/)
{
    const Group* group = GetGroup();
    if (HasFlag(PLAYER_FLAGS, PLAYER_FLAGS_GROUP_LEADER))
    {
        if (remove || !group || group->GetLeaderGuid() != GetObjectGuid())
        {
            RemoveFlag(PLAYER_FLAGS, PLAYER_FLAGS_GROUP_LEADER);
        }
    }
    else if (!remove && group && group->GetLeaderGuid() == GetObjectGuid())
    {
        SetFlag(PLAYER_FLAGS, PLAYER_FLAGS_GROUP_LEADER);
    }
}

/**
 * @brief Stores the player's original non-battleground group reference.
 *
 * @param group The original group, or NULL to clear it.
 * @param subgroup The original subgroup index.
 */
void Player::SetOriginalGroup(Group* group, int8 subgroup)
{
    if (group == NULL)
    {
        m_originalGroup.unlink();
    }
    else
    {
        // never use SetOriginalGroup without a subgroup unless you specify NULL for group
        MANGOS_ASSERT(subgroup >= 0);
        m_originalGroup.link(group, this);
        m_originalGroup.setSubGroup((uint8)subgroup);
    }
}

bool Player::IsInSameRaidWith(Player const* p) const
{
    return p == this || (GetGroup() != NULL && GetGroup() == p->GetGroup());
}
