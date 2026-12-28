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

#include "TrainerPackets.h"
#include "WorldPacket.h"
#include "Opcodes.h"
#include "data/records/CreatureRecords.h"

void AppendTrainerSpell(WorldPacket& packet, TrainerSpell const& spell, uint8 state, uint32 cost, uint8 reqLevel)
{
    packet << uint32(spell.spell);
    packet << uint8(state);
    packet << uint32(cost);
    packet << uint8(reqLevel);
    packet << uint32(spell.reqSkill);
    packet << uint32(spell.reqSkillValue);
    for (int i = 0; i < MAX_TRAINER_REQ_ABILITIES; ++i)
    {
        packet << uint32(spell.reqAbility[i]);
    }
    packet << uint32(0);
}

void BuildTrainerBuySucceededPacket(WorldPacket& packet, ObjectGuid trainer, uint32 spellId)
{
    packet.Initialize(SMSG_TRAINER_BUY_SUCCEEDED, 8 + 4);
    packet << trainer;
    packet << uint32(spellId);
}

void BuildTrainerBuyFailedPacket(WorldPacket& packet, ObjectGuid trainer, uint32 spellId, TrainerBuyFailure reason)
{
    packet.Initialize(SMSG_TRAINER_BUY_FAILED, 8 + 4 + 4);
    packet << trainer;
    packet << uint32(spellId);
    packet << uint32(reason);
}
