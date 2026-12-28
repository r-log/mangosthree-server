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

#include "spells/data/tables/MovementTables.h"
#include "spells/data/SpellAuraDefines.h"
#include "spells/data/SpellMgr.h"
#include "data/dbc/SharedDefines.h"

namespace
{
    /// A jump spell and the speed it moves at, in yards a second, and the arc it flies.
    struct SpellJumpSpeed
    {
        uint32 spellId;
        float speed;
        bool naturalArc;    ///< true: the arc of natural gravity; false: the heights the spell's own effect names
        bool floorBow;      ///< true (with naturalArc false): a constant bow about the chord of the effect's floor height
        bool movesRooted;   ///< true: a rooted unit makes the jump too
    };

    /// The jumps whose Spell.dbc speed is 0 or differs from the retail spline, at the speed the retail 4.3.4 sniff
    /// (build 15595, 2012-05-28) measures for them: each pull's 3D leg over its SMSG_ON_MONSTER_MOVE MoveTime.
    constexpr SpellJumpSpeed JUMP_SPEEDS[] =
    {
        // Heroic Leap: 19 of 19 jumps at 49.6 to 49.8 on the ground distance, and on every one the bow of its parabola about
        // its chord (JumpGravity * MoveTime^2 / 8) is 2.50 yd, the floor of its effect (miscvalue 25), whatever the leap's
        // length (15.2 to 33.3 yd) or its drop (-23.9 to +3.9 yd): gravity 20 / MoveTime^2
        { 6544, 50.0f, false, true, false },
        { 92832, 50.0f, true, false, true },   // Leap of Faith's jump: packets 21369, 39813, 67099, 99028 and 133404, 49.95 to 50.00
        { 91809, 50.0f, true, false, false },  // the ghoul's Leap: packet 175074, 25.39 yd in 508 ms, gravity 19.29
    };

    /// A charge spell and the speed it moves at, in yards a second.
    struct SpellChargeSpeed
    {
        uint32 spellId;
        float speed;
    };

    /// The charges the retail 4.3.4 sniff (build 15595, 2012-05-28) measures at 22.9 to 28.1 yd/s, median 27.7 on the
    /// spline's path length (83 of 83 Charges, packet 48626: 15.18 yd in 550 ms), at 28.
    constexpr SpellChargeSpeed CHARGE_SPEEDS[] =
    {
        { 100, 28.0f },     // Charge
        { 3411, 28.0f },    // Intervene
        { 20252, 28.0f },   // Intercept
    };
}

float Spells::JumpSpeed(uint32 spellId)
{
    for (SpellJumpSpeed const& row : JUMP_SPEEDS)
    {
        if (row.spellId == spellId)
        {
            return row.speed;
        }
    }
    return 0.0f;
}

bool Spells::JumpFliesFloorBow(uint32 spellId)
{
    for (SpellJumpSpeed const& row : JUMP_SPEEDS)
    {
        if (row.spellId == spellId)
        {
            return row.floorBow;
        }
    }
    return false;
}

bool Spells::JumpFliesNaturalArc(uint32 spellId)
{
    for (SpellJumpSpeed const& row : JUMP_SPEEDS)
    {
        if (row.spellId == spellId)
        {
            return row.naturalArc;
        }
    }
    return false;
}

bool Spells::JumpMovesRooted(uint32 spellId)
{
    for (SpellJumpSpeed const& row : JUMP_SPEEDS)
    {
        if (row.spellId == spellId)
        {
            return row.movesRooted;
        }
    }
    return false;
}

float Spells::ChargeSpeed(uint32 spellId)
{
    for (SpellChargeSpeed const& row : CHARGE_SPEEDS)
    {
        if (row.spellId == spellId)
        {
            return row.speed;
        }
    }
    return 0.0f;
}
