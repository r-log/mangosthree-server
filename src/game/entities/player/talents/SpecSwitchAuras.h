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

#ifndef MANGOSSERVER_ENTITIES_PLAYER_TALENTS_SPECSWITCHAURAS_H
#define MANGOSSERVER_ENTITIES_PLAYER_TALENTS_SPECSWITCHAURAS_H

#include "Platform/Define.h"

/**
 * @file SpecSwitchAuras.h
 * @brief Which of a player's auras end when he switches specialization: the choice over a plain view of one aura.
 */

/// One aura the player holds, as the choice reads it.
struct SpecSwitchAura
{
    uint32 spellFamily;     ///< the spell family of the aura's spell
    bool ownCast;           ///< the player cast it on himself
    bool itemCast;          ///< an item cast it
    bool passive;           ///< a passive spell
    bool shapeshift;        ///< it changes his shape (a stance, a presence, a form)
    bool positive;          ///< a helpful spell
};

/// Whether `aura` ends at a specialization switch of a player whose class has the spell family `classFamily`: a
/// helpful aura of that family which he cast on himself, that is neither passive, nor a shape, nor an item's. Retail
/// 4.3.4 (build 15595) takes a priest's Inner Fire, Spell Warding, Fortitude and Shadow Protection off at the switch
/// and leaves Honorless Target and an item's aura. A harmful aura stays (Weakened Soul, Forbearance).
inline bool LeavesAtSpecSwitch(SpecSwitchAura const& aura, uint32 classFamily)
{
    return classFamily && aura.spellFamily == classFamily && aura.ownCast && aura.positive && !aura.itemCast &&
           !aura.passive && !aura.shapeshift;
}

#endif
