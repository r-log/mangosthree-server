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

#include "spells/classes/deathknight/frost/Lichbane.h"
#include "entities/unit/Unit.h"
#include "spells/hooks/PreHitHook.h"
#include "spells/hooks/Register.h"

namespace
{
    uint32 const LICHBANE_HIT = 56903;

    /// 56903 on an undead unit: twice the damage. The whole hit is doubled, after the done bonuses and a critical
    /// strike, so that it is exactly twice what another unit takes.
    SpellHandlerOutcome<void> LichbaneStrikes(PreHitContext& ctx)
    {
        if (DeathKnight::LichbaneDoubles(ctx.target.GetCreatureTypeMask()))
        {
            ctx.ScaleHit(2.0f);
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

bool DeathKnight::LichbaneDoubles(uint32 creatureTypeMask)
{
    return (creatureTypeMask & (1u << (CREATURE_TYPE_UNDEAD - 1))) != 0;
}

uint32 DeathKnight::RegisterLichbane(SpellHandlerRegistry& registry)
{
    return RegisterScript<PreHitHook>(registry, LICHBANE_HIT, &LichbaneStrikes) ? 1 : 0;
}
