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

#include "spells/classes/paladin/holy/SpeedOfLight.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "spells/hooks/AfterCastHook.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/Register.h"

#include <algorithm>

namespace
{
    uint32 const DIVINE_PROTECTION = 498;

    /// The run speed the talent gives for 4 seconds, cast at the caster.
    uint32 const SPEED_OF_LIGHT_BUFF = 85497;

    /// The talent's three ranks in the 4.3.4 client data; the second effect of each holds the speed in percent.
    uint32 const SPEED_OF_LIGHT_RANKS[] = { 85495, 85498, 85499 };

    /// 498, at the cast's end: a caster with a rank casts the buff at himself with the rank's percent. The cast has no
    /// triggering aura, so it starts procs like any triggered cast of a script.
    SpellHandlerOutcome<void> SpeedOfLightAfterCast(AfterCastContext& ctx)
    {
        int32 amount = 0;
        for (uint32 rank : SPEED_OF_LIGHT_RANKS)
        {
            if (SpellAuraHolder* holder = ctx.caster.Auras().GetSpellAuraHolder(rank))
            {
                amount = std::max(amount, AuraHandle(*holder).Amount(EFFECT_INDEX_1));
            }
        }
        int32 const points = Paladin::SpeedOfLightPoints(amount);
        if (points > 0)
        {
            int32 const basePoints[MAX_EFFECT_INDEX] = { points, 0, 0 };
            ctx.CastTriggered(ctx.caster, SPEED_OF_LIGHT_BUFF, basePoints);
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Paladin::RegisterSpeedOfLight(SpellHandlerRegistry& registry)
{
    return RegisterScript<AfterCastHook>(registry, DIVINE_PROTECTION, &SpeedOfLightAfterCast) ? 1 : 0;
}

int32 Paladin::SpeedOfLightPoints(int32 amount)
{
    return amount > 0 ? amount : 0;
}
