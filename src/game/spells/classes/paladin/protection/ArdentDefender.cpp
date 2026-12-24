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

#include "spells/classes/paladin/protection/ArdentDefender.h"
#include "spells/hooks/AbsorbHook.h"
#include "spells/hooks/Register.h"

#include <cstdint>

namespace
{
    /// Ardent Defender: the absorb effect 0 holds the percent (20).
    uint32 const ARDENT_DEFENDER = 31850;

    /// 31850: the aura is never spent. The hit's remaining damage loses the aura's percent, whatever the school, and
    /// the cut shows as absorbed.
    SpellHandlerOutcome<void> ArdentDefenderAbsorbs(AbsorbContext& ctx)
    {
        ctx.remaining -= Paladin::ArdentDefenderCut(ctx.remaining, ctx.aura.Amount(ctx.effIndex));
        return SpellHandlerOutcome<void>::Return();
    }
}

uint32 Paladin::RegisterArdentDefender(SpellHandlerRegistry& registry)
{
    return RegisterScript<AbsorbHook>(registry, ARDENT_DEFENDER, &ArdentDefenderAbsorbs) ? 1 : 0;
}

int32 Paladin::ArdentDefenderCut(int32 remaining, int32 percent)
{
    if (remaining <= 0 || percent <= 0)
    {
        return 0;
    }
    if (percent >= 100)
    {
        return remaining;
    }
    return int32(int64_t(remaining) * percent / 100);
}
