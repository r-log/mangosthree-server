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

#ifndef MANGOS_H_PRIMARYTALENTTREE
#define MANGOS_H_PRIMARYTALENTTREE

#include "Platform/Define.h"

class Player;

/**
 * @file PrimaryTalentTree.h
 * @brief The primary talent tree of a character's active spec, shared by the opcodes that name it.
 *
 * Free functions, not Player members: the class is at its method gate. The tree is named by the
 * first talent point learned (Player::LearnTalent), by CMSG_LEARN_TALENT_GROUP's tabPage and by
 * CMSG_SET_PRIMARY_TALENT_TREE.
 */

/// Names `tabId` as the primary tree of the active spec of `player` and gives what the tree
/// brings: its mastery spells, its primary spells, the mana regeneration and the armor
/// specialization of its role. The caller has checked that the active spec has no tree yet.
void ApplyPrimaryTalentTree(Player& player, uint32 tabId);

/// The client's choice of a tree by its order index (the tree's `OrderIndex` in TalentTab.dbc, the
/// client's n - 1). Refused, with nothing changed, when the index is out of range, the active spec
/// already has a tree, no talent point is free (the client's own gate), or the tree is not one of
/// the player's class. Returns whether the tree was applied.
bool ChoosePrimaryTalentTree(Player& player, uint32 orderIndex);

#endif
