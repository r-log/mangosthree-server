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

#ifndef MANGOSSERVER_SPELLS_DATA_TABLES_MOVEMENTTABLES_H
#define MANGOSSERVER_SPELLS_DATA_TABLES_MOVEMENTTABLES_H

#include "Platform/Define.h"

/**
 * @file MovementTables.h
 * @brief How a jump or a charge moves: its speed and the path it flies.
 */

namespace Spells
{
    /// The speed, in yards a second, at which a jump of `spellId` moves where the retail spline shows one that the
    /// client's data lacks or differs from; 0 for a spell the table does not hold. Spell::EffectJump moves a jump the
    /// table names at this speed and every other jump as before. Heroic Leap (6544), Leap of Faith's jump (92832)
    /// and the ghoul's Leap (91809): 50.
    float JumpSpeed(uint32 spellId);

    /// Whether a jump the table names flies the arc of natural gravity (Leap of Faith's, 92832, and the ghoul's Leap,
    /// 91809), not the heights the spell's own effect names (Heroic Leap's, 6544); false for a spell the table does not hold.
    bool JumpFliesNaturalArc(uint32 spellId);

    /// Whether a jump the table names flies a constant bow about its chord, the floor height of the spell's own effect
    /// (EffectMiscValue / 10 yd), whatever its length and slope (Heroic Leap's, 6544: 2.5 yd, retail 19 of 19); false
    /// for a spell the table does not hold.
    bool JumpFliesFloorBow(uint32 spellId);

    /// Whether a jump the table names moves a rooted unit: Leap of Faith's (92832), which pulls a rooted friend (the
    /// root stays on him after he lands). Every other jump is refused to a rooted unit.
    bool JumpMovesRooted(uint32 spellId);

    /// The speed, in yards a second, at which a charge of `spellId` moves (Spell::EffectCharge); 0 for a spell the
    /// table does not hold, which moves at 24. Charge (100), Intercept (20252) and Intervene (3411): 28.
    float ChargeSpeed(uint32 spellId);
}

#endif
