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

#ifndef MANGOS_H_COOLDOWNFACTS
#define MANGOS_H_COOLDOWNFACTS

#include "Platform/Define.h"
#include "Utilities/ObjectGuid.h"

#include <functional>
#include <vector>

/// A cooldown started for the client: the spell whose timer starts (possibly at 0) and its owner.
struct CooldownEventFact
{
    uint32 spellId = 0;
    ObjectGuid owner;
};

/// Reports a CooldownEventFact; the owner turns it into the client's packet.
typedef std::function<void(CooldownEventFact const& fact)> CooldownEventSink;

/// Every cooldown of an owner cleared at once: the owner and the spell ids, in spell id order.
struct CooldownsClearedFact
{
    ObjectGuid owner;
    std::vector<uint32> spellIds;
};

/// Reports a CooldownsClearedFact; the owner turns it into the client's packet.
typedef std::function<void(CooldownsClearedFact const& fact)> CooldownsClearedSink;

/// A running cooldown cut short: the spell, its owner and the milliseconds the client moves the
/// cooldown's end by, negative for a cut.
struct CooldownModifiedFact
{
    uint32 spellId = 0;
    ObjectGuid owner;
    int32 deltaMs = 0;
};

/// Reports a CooldownModifiedFact; the owner turns it into the client's packet.
typedef std::function<void(CooldownModifiedFact const& fact)> CooldownModifiedSink;

#endif
