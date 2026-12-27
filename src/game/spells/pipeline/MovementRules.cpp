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

#include "spells/pipeline/MovementRules.h"

#include "data/dbc/DBCStructure.h"
#include "movement/MovementInfo.h"

bool Spells::GoesSomewhere(uint32 movementFlags)
{
    return (movementFlags & (MOVEFLAG_FORWARD | MOVEFLAG_BACKWARD | MOVEFLAG_STRAFE_LEFT | MOVEFLAG_STRAFE_RIGHT |
                             MOVEFLAG_FALLING | MOVEFLAG_ASCENDING | MOVEFLAG_DESCENDING)) != 0;
}

bool Spells::MovementEndsCast(SpellEntry const& spell, SpellInterruptsEntry const* interrupts, uint32 castTime)
{
    if (!interrupts || !(interrupts->InterruptFlags & SPELL_INTERRUPT_FLAG_MOVEMENT) ||
        spell.HasAttribute(SPELL_ATTR_EX2_AUTOREPEAT_FLAG))
    {
        return false;
    }
    return castTime > 0 ||
           (interrupts->AuraInterruptFlags_0 & (AURA_INTERRUPT_FLAG_MOVE | AURA_INTERRUPT_FLAG_TURNING)) != 0;
}

bool Spells::MovementEndsChannel(SpellInterruptsEntry const* interrupts)
{
    return interrupts && (interrupts->ChannelInterruptFlags_0 & CHANNEL_FLAG_MOVEMENT) != 0;
}

bool Spells::MovementForbidsCast(SpellEntry const& spell, SpellInterruptsEntry const* interrupts, uint32 castTime)
{
    bool const channeled =
        spell.HasAttribute(SPELL_ATTR_EX_CHANNELED_1) || spell.HasAttribute(SPELL_ATTR_EX_CHANNELED_2);
    return MovementEndsCast(spell, interrupts, castTime) ||
           (channeled && (MovementEndsChannel(interrupts) ||
                          (interrupts && (interrupts->ChannelInterruptFlags_0 & CHANNEL_FLAG_TURNING) != 0)));
}
