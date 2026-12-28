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

#ifndef MANGOS_H_COOLDOWNPACKETS
#define MANGOS_H_COOLDOWNPACKETS

#include "spells/CooldownFacts.h"

#include <map>

class WorldPacket;

/// Initializes `packet` as the client's cooldown event: the spell id, then the owner's guid.
void BuildCooldownEventPacket(WorldPacket& packet, CooldownEventFact const& fact);

/// Initializes `packet` as the client's clear of every cooldown: the owner's bit-packed guid around
/// the count and every spell id of `fact`, in its order.
void BuildClearCooldownsPacket(WorldPacket& packet, CooldownsClearedFact const& fact);

/// Initializes `packet` as the client's cut of a running cooldown: the spell id, the owner's guid,
/// then the signed milliseconds the client moves the cooldown's end by.
void BuildModifyCooldownPacket(WorldPacket& packet, CooldownModifiedFact const& fact);

/// Initializes `packet` as the client's category cooldown modifiers: the count in 23 bits, then per
/// category of `reductions` its id and the milliseconds the client takes off its cooldown.
void BuildCategoryCooldownPacket(WorldPacket& packet, std::map<uint32, int32> const& reductions);

#endif
