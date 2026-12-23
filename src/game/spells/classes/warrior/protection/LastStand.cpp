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

#include "spells/classes/warrior/protection/LastStand.h"
#include "entities/unit/Unit.h"
#include "spells/hooks/DummyEffectHook.h"
#include "spells/hooks/Register.h"

namespace
{
    /// The effect of Last Stand (12975) that holds the percent: the dummy effect at the caster.
    SpellEffectIndex const PERCENT_EFFECT = EFFECT_INDEX_0;

    /// 12975, its dummy effect: the caster casts 12976 at himself, triggered, with the effect's value (30) as a percent
    /// of his maximum health in its first effect. The effect ends.
    SpellHandlerOutcome<void> LastStandDummy(DummyEffectContext& ctx)
    {
        if (ctx.effIndex != PERCENT_EFFECT)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        int32 const points[MAX_EFFECT_INDEX] = { Warrior::LastStandHealth(ctx.caster.GetMaxHealth(), ctx.value), 0, 0 };
        ctx.CastTriggered(ctx.caster, Warrior::LAST_STAND_HEALTH, points);
        return SpellHandlerOutcome<void>::Return();
    }
}

uint32 Warrior::RegisterLastStand(SpellHandlerRegistry& registry)
{
    return RegisterScript<DummyEffectHook>(registry, LAST_STAND, &LastStandDummy) ? 1 : 0;
}

int32 Warrior::LastStandHealth(uint32 maxHealth, int32 percent)
{
    if (percent <= 0)
    {
        return 0;
    }
    return int32(uint64(maxHealth) * uint64(percent) / 100);
}
