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

#ifndef MANGOS_H_TRAINERPACKETS
#define MANGOS_H_TRAINERPACKETS

#include "Platform/Define.h"
#include "Utilities/ObjectGuid.h"

struct TrainerSpell;
class WorldPacket;

/// Appends one spell of the trainer list as the client reads it (`CGPlayer_C::OnTrainerList`): the spell,
/// its state, cost and required level, the required skill and rank, the three required abilities and the
/// required talent tree.
void AppendTrainerSpell(WorldPacket& packet, TrainerSpell const& spell, uint8 state, uint32 cost, uint8 reqLevel);

/// The reason of a refused trainer purchase, as the client prints it.
enum TrainerBuyFailure
{
    TRAINER_BUY_UNAVAILABLE      = 0,
    TRAINER_BUY_NOT_ENOUGH_MONEY = 1,
    TRAINER_BUY_NOT_ENOUGH_SKILL = 2
};

/// Initializes `packet` as the answer to a purchase that succeeded: the trainer and the spell.
void BuildTrainerBuySucceededPacket(WorldPacket& packet, ObjectGuid trainer, uint32 spellId);

/// Initializes `packet` as the answer to a refused purchase: the trainer, the spell and the reason
/// (Wow.exe 0x55EF20).
void BuildTrainerBuyFailedPacket(WorldPacket& packet, ObjectGuid trainer, uint32 spellId, TrainerBuyFailure reason);

#endif
