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

#ifndef MANGOS_H_LFG_JOIN_RESULT
#define MANGOS_H_LFG_JOIN_RESULT

/// 4.3.4 wire values for SMSG_LFG_JOIN_RESULT's Result byte
/// (per-code client messages noted on the values).
enum LfgJoinResult
{
    ERR_LFG_OK                                  = 0x00,
    ERR_LFG_ROLE_CHECK_FAILED                   = 0x1B,   ///< detail 3/4 selects the specific text
    ERR_LFG_GROUP_FULL                          = 0x1C,
    ERR_LFG_INTERNAL_ERROR                      = 0x1E,
    ERR_LFG_NO_SLOTS_PLAYER                     = 0x1F,   ///< does not meet requirements
    ERR_LFG_MISMATCHED_SLOTS                    = 0x20,   ///< mixed dungeon/raid/random
    ERR_LFG_PARTY_PLAYERS_FROM_DIFFERENT_REALMS = 0x21,
    ERR_LFG_MEMBERS_NOT_PRESENT                 = 0x22,
    ERR_LFG_GET_INFO_TIMEOUT                    = 0x23,
    ERR_LFG_INVALID_SLOT                        = 0x24,
    ERR_LFG_DESERTER_PLAYER                     = 0x25,
    ERR_LFG_DESERTER_PARTY                      = 0x26,
    ERR_LFG_RANDOM_COOLDOWN_PLAYER              = 0x27,
    ERR_LFG_RANDOM_COOLDOWN_PARTY               = 0x28,
    ERR_LFG_TOO_MANY_MEMBERS                    = 0x29,
    ERR_LFG_CANT_USE_DUNGEONS                   = 0x2A,   ///< using BG/arena system
    ERR_LFG_ROLE_CHECK_FAILED2                  = 0x2B,   ///< generic text only; no detail dispatch
};

#endif
