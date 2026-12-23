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
 * @file QuestHandler.cpp
 * @brief A quest giver's dialog status: the mark it shows a player, which the quest handlers and
 * the player's quest giver updates ask for.
 */

#include "Utilities/Errors.h"
#include "Platform/Define.h"
#include "Log/Log.h"
#include "WorldPacket.h"
#include "session/WorldSession.h"
#include "Opcodes.h"
#include "data/hooks/GameConfig.h"
#include "data/world/ObjectMgr.h"
#include "entities/creature/Creature.h"
#include "entities/gameobject/GameObject.h"
#include "entities/player/achievements/AchievementMgr.h"
#include "entities/player/Player.h"
#include "entities/object/GossipDef.h"
#include "data/world/QuestDef.h"
#include "entities/player/PlayerRegistry.h"
#include "data/hooks/ScriptHooks.h"
#include "social/groups/Group.h"
#include "persistence/characters/quests/QuestTrackerRepository.h"

