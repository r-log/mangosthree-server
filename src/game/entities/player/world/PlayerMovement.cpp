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
#include "entities/object/UpdateMask.h"
#include "data/world/QuestDef.h"
#include "maps/GridNotifiersImpl.h"
#include "data/world/ObjectMgr.h"
#include "entities/creature/Pet.h"
#include "Utilities/Util.h"
#include "entities/player/social/SocialMgr.h"
#include "entities/player/achievements/AchievementMgr.h"
#include "data/dbc/DBCStores.h"
#include "data/dbc/DB2Stores.h"
#include "entities/creature/Vehicle.h"
#include "data/world/DisableMgr.h"
#include "Time/GameTime.h"
#include "State.h"
#include "entities/unit/UnitAuras.h"
#include "spells/data/SpellAuraDefines.h"

#include <cmath>

/**
 * @brief Forces or clears rooted movement for the player.
 *
 * @param enable True to root the player; false to unroot them.
 */
void Player::SetRoot(bool enable)
{
    SendEmissions(m_motion->Apply(Motion::FlagChange(Motion::ChangeType::Root, enable), GameTime::GetGameTimeMS()));
}

/**
 * @brief Enables or disables water walking for the player.
 *
 * @param enable True to enable water walking; false to restore normal movement.
 */
void Player::SetWaterWalk(bool enable)
{
    SendEmissions(m_motion->Apply(Motion::FlagChange(Motion::ChangeType::WaterWalk, enable), GameTime::GetGameTimeMS()));
}

/**
 * @brief Levitates (gravity off) or lands the player through the kernel: the
 * gravity-disable/enable mover form and, on the ack, the observers' update.
 *
 * @param enable true to levitate.
 */
void Player::SetLevitate(bool enable)
{
    // Gravity off is what "levitate" means on the wire (design v2 §7's matrix); the
    // legacy builder sent the opposite gravity opcode.
    SendEmissions(m_motion->Apply(Motion::FlagChange(Motion::ChangeType::GravityDisabled, enable), GameTime::GetGameTimeMS()));
}

/**
 * @brief Enables or disables flying movement flags for the player.
 *
 * @param enable True to enable flight-related movement flags; false to clear them.
 */
void Player::SetCanFly(bool enable)
{
    SendEmissions(m_motion->Apply(Motion::FlagChange(Motion::ChangeType::CanFly, enable), GameTime::GetGameTimeMS()));
}

/// Whether an aura lets him fly: a flying mount's or a fly aura.
bool Player::IsFreeFlying() const
{
    return Auras().HasAuraType(SPELL_AURA_MOD_FLIGHT_SPEED_MOUNTED) || Auras().HasAuraType(SPELL_AURA_FLY);
}

/**
 * @brief Enables or disables feather fall movement for the player.
 *
 * @param enable True to enable feather fall; false to restore normal falling.
 */
void Player::SetFeatherFall(bool enable)
{
    SendEmissions(m_motion->Apply(Motion::FlagChange(Motion::ChangeType::FeatherFall, enable), GameTime::GetGameTimeMS()));
    if (!enable)
    {
        SetFallInformation(0, Where().Z());
    }
}

/**
 * @brief Enables or disables hover movement for the player.
 *
 * @param enable True to enable hovering; false to disable it.
 */
void Player::SetHover(bool enable)
{
    SendEmissions(m_motion->Apply(Motion::FlagChange(Motion::ChangeType::Hover, enable), GameTime::GetGameTimeMS()));
}

/**
 * @brief Refreshes stored fall tracking data when movement indicates a new fall state.
 *
 * @param minfo The current movement information.
 * @param opcode The movement opcode being processed.
 */
void Player::UpdateFallInformationIfNeed(MovementInfo const& minfo, bool landed)
{
    if (m_lastFallTime >= minfo.GetFallTime() || m_lastFallZ <= minfo.GetPos()->z || landed)
    {
        SetFallInformation(minfo.GetFallTime(), minfo.GetPos()->z);
    }
}

bool Player::IsHasDelayedTeleport() const
{
    // We should not execute delayed teleports for now dead players but has been alive at teleport
    // because we don't want player's ghost teleported from graveyard
    return m_bHasDelayedTeleport && (IsAlive() || !m_bHasBeenAliveAtDelayedTeleport);
}

bool Player::SetDelayedTeleportFlagIfCan()
{
    m_bHasDelayedTeleport = m_bCanDelayTeleport;
    m_bHasBeenAliveAtDelayedTeleport = IsAlive();
    return m_bHasDelayedTeleport;
}

void Player::ScheduleDelayedOperation(uint32 operation)
{
    if (operation < DELAYED_END)
    {
        m_DelayedOperations |= operation;
    }
}

void Player::SetSummonPoint(uint32 mapid, float x, float y, float z)
{
    m_summon_expire = time(NULL) + MAX_PLAYER_SUMMON_DELAY;
    m_summon_mapid = mapid;
    m_summon_x = x;
    m_summon_y = y;
    m_summon_z = z;
}

void Player::SetFallInformation(uint32 time, float z)
{
    m_lastFallTime = time;
    m_lastFallZ = z;
}
