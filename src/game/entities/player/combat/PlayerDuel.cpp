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

#include <vector>
#include "entities/player/Player.h"
#include "data/records/Language.h"
#include "Database/DatabaseEnv.h"
#include "Log/Log.h"
#include "entities/player/combat/PlayerCombatNotices.h"
#include "entities/object/UpdateMask.h"
#include "data/world/QuestDef.h"
#include "maps/GridNotifiersImpl.h"
#include "data/world/ObjectMgr.h"
#include "entities/creature/Pet.h"
#include "Utilities/Util.h"
#include "entities/player/social/SocialMgr.h"
#include "entities/player/achievements/AchievementMgr.h"
#include "spells/auras/SpellAuras.h"
#include "data/dbc/DBCStores.h"
#include "data/dbc/DB2Stores.h"
#include "entities/creature/Vehicle.h"
#include "data/world/DisableMgr.h"
#include "maps/Map.h"
#include "entities/unit/UnitCasting.h"

#include <cmath>
// If players are too far way of duel flag... then player loose the duel
void Player::CheckDuelDistance(time_t currTime)
{
    if (!duel)
    {
        return;
    }

    GameObject* obj = GetMap()->GetGameObject(GetGuidValue(PLAYER_DUEL_ARBITER));
    if (!obj)
    {
        // player not at duel start map
        DuelComplete(DUEL_FLED);
        return;
    }

    if (duel->outOfBound == 0)
    {
        if (!InReach(*this, *obj, 50))
        {
            duel->outOfBound = currTime;

            sPlayerCombatNotices.DuelOutOfBounds(*this);
        }
    }
    else
    {
        if (InReach(*this, *obj, 40))
        {
            duel->outOfBound = 0;

            sPlayerCombatNotices.DuelInBounds(*this);
        }
        else if (currTime >= (duel->outOfBound + 10))
        {
            DuelComplete(DUEL_FLED);
        }
    }
}

/**
 * @brief Finalizes an active duel and cleans up all duel state.
 *
 * @param type The duel completion result.
 */
void Player::DuelComplete(DuelCompleteType type)
{
    // duel not requested
    if (!duel)
    {
        return;
    }

    Player* opponent = duel->opponent;

    // opponent may have been removed (disconnect during duel)
    if (!opponent)
    {
        // Remove Duel Flag object
        if (GameObject* obj = GetMap()->GetGameObject(GetGuidValue(PLAYER_DUEL_ARBITER)))
        {
            duel->initiator->Casting().RemoveGameObject(obj, true);
        }

        SetGuidValue(PLAYER_DUEL_ARBITER, ObjectGuid());
        SetUInt32Value(PLAYER_DUEL_TEAM, 0);
        delete duel;
        duel = NULL;
        return;
    }

    sPlayerCombatNotices.DuelCompleted(*this, *opponent, type);

    if (type == DUEL_WON)
    {
        GetAchievementMgr().UpdateAchievementCriteria(ACHIEVEMENT_CRITERIA_TYPE_LOSE_DUEL, 1);
        opponent->GetAchievementMgr().UpdateAchievementCriteria(ACHIEVEMENT_CRITERIA_TYPE_WIN_DUEL, 1);
    }

    // Remove Duel Flag object
    if (GameObject* obj = GetMap()->GetGameObject(GetGuidValue(PLAYER_DUEL_ARBITER)))
    {
        duel->initiator->Casting().RemoveGameObject(obj, true);
    }

    /* remove auras */
    // TODO: Needs a simpler method
    std::vector<uint32> auras2remove;
    UnitAuras::SpellAuraHolderMap const& vAuras = opponent->Auras().GetSpellAuraHolderMap();
    for (UnitAuras::SpellAuraHolderMap::const_iterator i = vAuras.begin(); i != vAuras.end(); ++i)
    {
        SpellAuraHolder const* aura = i->second;
        if (!aura->IsPositive() && aura->GetCasterGuid() == GetObjectGuid() && aura->GetAuraApplyTime() >= duel->startTime)
        {
            auras2remove.push_back(aura->GetId());
        }
    }

    for (size_t i = 0; i < auras2remove.size(); ++i)
    {
        opponent->Auras().RemoveAurasDueToSpell(auras2remove[i]);
    }

    auras2remove.clear();
    UnitAuras::SpellAuraHolderMap const& auras = Auras().GetSpellAuraHolderMap();
    for (UnitAuras::SpellAuraHolderMap::const_iterator i = auras.begin(); i != auras.end(); ++i)
    {
        SpellAuraHolder const* aura = i->second;
        if (!aura->IsPositive() && aura->GetCasterGuid() == opponent->GetObjectGuid() && aura->GetAuraApplyTime() >= duel->startTime)
        {
            auras2remove.push_back(aura->GetId());
        }
    }
    for (size_t i = 0; i < auras2remove.size(); ++i)
    {
        Auras().RemoveAurasDueToSpell(auras2remove[i]);
    }

    // cleanup combo points
    if (GetComboTargetGuid() == opponent->GetObjectGuid())
    {
        ClearComboPoints();
    }
    else if (GetComboTargetGuid() == opponent->GetPetGuid())
    {
        ClearComboPoints();
    }

    if (opponent->GetComboTargetGuid() == GetObjectGuid())
    {
        opponent->ClearComboPoints();
    }
    else if (opponent->GetComboTargetGuid() == GetPetGuid())
    {
        opponent->ClearComboPoints();
    }

    // cleanups
    SetGuidValue(PLAYER_DUEL_ARBITER, ObjectGuid());
    SetUInt32Value(PLAYER_DUEL_TEAM, 0);
    opponent->SetGuidValue(PLAYER_DUEL_ARBITER, ObjectGuid());
    opponent->SetUInt32Value(PLAYER_DUEL_TEAM, 0);

    delete opponent->duel;
    opponent->duel = NULL;
    delete duel;
    duel = NULL;
}

void Player::SendDuelCountdown(uint32 counter)
{
    sPlayerCombatNotices.DuelCountdown(*this, counter);
}
