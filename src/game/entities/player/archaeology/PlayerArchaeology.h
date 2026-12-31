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

#ifndef MANGOS_H_PLAYERARCHAEOLOGY
#define MANGOS_H_PLAYERARCHAEOLOGY

#include "Platform/Define.h"
#include "ArchaeologyMgr.h"

class Player;
class SqlQueryHolder;

/// A character's Archaeology, on the owner's side: what drives ArchaeologyMgr.
namespace PlayerArchaeology
{
    /// The character's Archaeology, made at first use.
    ArchaeologyMgr& MgrOf(Player& player);

    /// Takes the login's saved rows, then gives what the skill and level now open.
    void Load(Player& player, SqlQueryHolder* holder);

    /// Writes the rows changed since the last save, queued.
    void Save(Player& player);

    /// The skill or the level changed: fills missing projects and dig sites, or forgets them when the
    /// skill is gone, and shows them in the client's fields. Does nothing while the character loads.
    void Refresh(Player& player);

    /// What new sites and projects are chosen by, of this character now.
    ArchaeologyMgr::Choice ChoiceFor(Player const& player);

    /// Writes the current projects and dig sites into the client's fields.
    void WriteFields(Player& player);

    /// A random whole number from `min` to `max`.
    uint32 Roll(uint32 min, uint32 max);
}

#endif
