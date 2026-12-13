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

#include "spells/classes/warrior/fury/Slam.h"
#include "entities/Unit.h"

namespace
{
    /// 1464 (Slam), its first effect, the dummy effect at the target: the caster casts the hit at the target with the
    /// dummy's value as the hit's first effect, triggered; the effect ends, with no target as with one.
    SpellHandlerOutcome<void> SlamDummy(DummyEffectContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_0)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        if (ctx.target)
        {
            int32 const points[MAX_EFFECT_INDEX] = { ctx.value, 0, 0 };
            ctx.CastTriggered(*ctx.target, Warrior::SLAM_HIT, points);
        }
        return SpellHandlerOutcome<void>::Return();
    }
}

uint32 Warrior::RegisterSlam(SpellHandlerRegistry& registry)
{
    return RegisterScript<DummyEffectHook>(registry, SLAM, &SlamDummy);
}
