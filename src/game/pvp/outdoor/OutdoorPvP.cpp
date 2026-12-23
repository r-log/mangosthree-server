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

#include "OutdoorPvP.h"
#include "data/records/Language.h"
#include "data/world/ObjectMgr.h"
#include "entities/object/Object.h"
#include "entities/gameobject/GameObject.h"
#include "entities/player/Player.h"
#include "entities/player/PlayerRegistry.h"
#include "maps/Map.h"
#include "social/groups/Group.h"
#include "entities/player/PlayerSession.h"
#include "entities/unit/UnitAuras.h"

void ZonePlayerSet::Insert(ObjectGuid guid, bool isMainZone)
{
    std::lock_guard<std::mutex> guard(m_lock);
    m_players[guid] = isMainZone;
}

bool ZonePlayerSet::Erase(ObjectGuid guid)
{
    std::lock_guard<std::mutex> guard(m_lock);
    return m_players.erase(guid) != 0;
}

GuidZoneMap ZonePlayerSet::Snapshot() const
{
    std::lock_guard<std::mutex> guard(m_lock);
    return m_players;
}

/**
   Function that adds a player to the players of the affected outdoor pvp zones

   @param   player to add
   @param   whether zone is main outdoor pvp zone or a affected zone
 */
void OutdoorPvP::HandlePlayerEnterZone(Player* player, bool isMainZone)
{
    m_zonePlayers.Insert(player->GetObjectGuid(), isMainZone);
}

/**
   Function that removes a player from the players of the affected outdoor pvp zones

   @param   player to remove
   @param   whether zone is main outdoor pvp zone or a affected zone
 */
void OutdoorPvP::HandlePlayerLeaveZone(Player* player, bool isMainZone)
{
    if (m_zonePlayers.Erase(player->GetObjectGuid()))
    {
        // remove the world state information from the player
        if (isMainZone && !player->GetSession()->PlayerLogout())
        {
            SendRemoveWorldStates(player);
        }

        sLog.outDebug("Player %s left an Outdoor PvP zone", player->GetName());
    }
}

/**
   Function that updates the world state for all the players of the outdoor pvp zone

   @param   world state to update
   @param   new world state value
 */
void OutdoorPvP::SendUpdateWorldState(uint32 field, uint32 value)
{
    GuidZoneMap const players = m_zonePlayers.Snapshot();
    for (GuidZoneMap::const_iterator itr = players.begin(); itr != players.end(); ++itr)
    {
        // only send world state update to main zone
        if (!itr->second)
        {
            continue;
        }

        if (Player* player = sPlayerRegistry.Find(itr->first))
        {
            player->SendUpdateWorldState(field, value);
        }
    }
}

/**
 * @brief Applies outdoor PvP initialization state to a newly created game object.
 *
 * @param go The created game object.
 */
void OutdoorPvP::HandleGameObjectCreate(GameObject* go)
{
    // set initial data and activate capture points
    if (go->GetGOInfo()->type == GAMEOBJECT_TYPE_CAPTURE_POINT)
    {
        CapturePointSlider value;
        if (sOutdoorPvPMgr.GetCapturePointSlider(go->GetEntry(), value))
        {
            go->SetCapturePointSlider(value.Value, value.IsLocked);
        }
        else
        {
            go->SetCapturePointSlider(CAPTURE_SLIDER_MIDDLE, false);
        }
    }
}

/**
 * @brief Persists outdoor PvP state from a game object before it is removed.
 *
 * @param go The removed game object.
 */
void OutdoorPvP::HandleGameObjectRemove(GameObject* go)
{
    // save capture point slider value (negative value if locked)
    if (go->GetGOInfo()->type == GAMEOBJECT_TYPE_CAPTURE_POINT)
    {
        CapturePointSlider value(go->GetCapturePointSliderValue(), go->getLootState() != GO_ACTIVATED);
        sOutdoorPvPMgr.SetCapturePointSlider(go->GetEntry(), value);
    }
}

/**
   Function that handles player kills in the main outdoor pvp zones

   @param   player who killed another player
   @param   victim who was killed
 */
void OutdoorPvP::HandlePlayerKill(Player* killer, Player* victim)
{
    if (Group* group = killer->GetGroup())
    {
        for (GroupReference* itr = group->GetFirstMember(); itr != NULL; itr = itr->next())
        {
            Player* groupMember = itr->getSource();

            if (!groupMember)
            {
                continue;
            }

            // skip if too far away
            if (!groupMember->IsAtGroupRewardDistance(victim))
            {
                continue;
            }

            // creature kills must be notified, even if not inside objective / not outdoor pvp active
            // player kills only count if active and inside objective
            if (groupMember->CanUseCapturePoint())
            {
                HandlePlayerKillInsideArea(groupMember);
            }
        }
    }
    else
    {
        // creature kills must be notified, even if not inside objective / not outdoor pvp active
        if (killer && killer->CanUseCapturePoint())
        {
            HandlePlayerKillInsideArea(killer);
        }
    }
}

// apply a team buff for the main and affected zones
void OutdoorPvP::BuffTeam(Team team, uint32 spellId, bool remove /*= false*/)
{
    GuidZoneMap const players = m_zonePlayers.Snapshot();
    for (GuidZoneMap::const_iterator itr = players.begin(); itr != players.end(); ++itr)
    {
        // a player on a map this thread does not own is buffed by that map's own update
        if (Map::PostTeamBuff(itr->first, team, spellId, remove))
        {
            continue;
        }

        Player* player = sPlayerRegistry.Find(itr->first);
        if (player && player->GetTeam() == team)
        {
            if (remove)
            {
                player->Auras().RemoveAurasDueToSpell(spellId);
            }
            else
            {
                player->CastSpell(player, spellId, true);
            }
        }
    }
}

/**
 * @brief Selects the banner art kit for a controlling team.
 *
 * @param team The controlling team.
 * @param artKitAlliance The alliance art kit id.
 * @param artKitHorde The horde art kit id.
 * @param artKitNeutral The neutral art kit id.
 * @return uint32 The selected banner art kit id.
 */
uint32 OutdoorPvP::GetBannerArtKit(Team team, uint32 artKitAlliance /*= CAPTURE_ARTKIT_ALLIANCE*/, uint32 artKitHorde /*= CAPTURE_ARTKIT_HORDE*/, uint32 artKitNeutral /*= CAPTURE_ARTKIT_NEUTRAL*/)
{
    switch (team)
    {
        case ALLIANCE:
            return artKitAlliance;
        case HORDE:
            return artKitHorde;
        default:
            return artKitNeutral;
    }
}

/**
 * @brief Resolves a banner game object by guid and updates its visual state.
 *
 * @param objRef A world object providing map context.
 * @param goGuid The banner game object guid.
 * @param artKit The art kit to apply.
 * @param animId The animation id to play.
 */
void OutdoorPvP::SetBannerVisual(const WorldObject* objRef, ObjectGuid goGuid, uint32 artKit, uint32 animId)
{
    if (GameObject* go = objRef->GetMap()->GetGameObject(goGuid))
    {
        SetBannerVisual(go, artKit, animId);
    }
}

/**
 * @brief Updates a banner game object's animation and art kit.
 *
 * @param go The banner game object.
 * @param artKit The art kit to apply.
 * @param animId The animation id to play.
 */
void OutdoorPvP::SetBannerVisual(GameObject* go, uint32 artKit, uint32 animId)
{
    go->SendGameObjectCustomAnim(go->GetObjectGuid(), animId);
    go->SetGoArtKit(artKit);
    go->Refresh();
}

/**
 * @brief Toggles respawn state for an outdoor PvP game object.
 *
 * @param objRef A world object providing map context.
 * @param goGuid The game object guid.
 * @param respawn True to refresh the game object, false to despawn it.
 */
void OutdoorPvP::RespawnGO(const WorldObject* objRef, ObjectGuid goGuid, bool respawn)
{
    if (GameObject* go = objRef->GetMap()->GetGameObject(goGuid))
    {
        go->SetRespawnTime(7 * DAY);

        if (respawn)
        {
            go->Refresh();
        }
        else if (go->isSpawned())
        {
            go->SetLootState(GO_JUST_DEACTIVATED);
        }
    }
}
