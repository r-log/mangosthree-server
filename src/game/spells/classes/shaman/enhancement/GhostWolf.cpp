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

#include "spells/classes/shaman/enhancement/GhostWolf.h"
#include "entities/Unit.h"

namespace
{
    typedef SpellHandlerOutcome<void> VoidOutcome;

    uint32 const GHOST_WOLF = 2645;
    uint32 const GHOST_WOLF_SPEED_FLOOR = 67116;

    /// 2645: Ghost Wolf: when its holder is added to the shaman, not while he loads (the character's auras bring the
    /// floor back), the floor 67116 is put on him if he does not hold it, cast at himself, triggered. Nothing at the
    /// call before the stacking checks.
    VoidOutcome GhostWolfApplied(AuraApplyContext& ctx)
    {
        if (ctx.real && !ctx.target.IsLoading() && !ctx.target.HasAura(GHOST_WOLF_SPEED_FLOOR))
        {
            ctx.CastTriggered(ctx.target, GHOST_WOLF_SPEED_FLOOR);
        }
        return VoidOutcome::Continue();
    }

    /// 2645: Ghost Wolf: when it leaves the shaman, for any reason but the unit's deletion, the floor leaves him with it.
    VoidOutcome GhostWolfRemoved(AuraRemoveContext& ctx)
    {
        if (ctx.target.HasAura(GHOST_WOLF_SPEED_FLOOR))
        {
            ctx.RemoveAura(ctx.target, GHOST_WOLF_SPEED_FLOOR);
        }
        return VoidOutcome::Continue();
    }
}

uint32 Shaman::RegisterGhostWolf(SpellHandlerRegistry& registry)
{
    uint32 rows = RegisterScript<AuraApplyHook>(registry, GHOST_WOLF, &GhostWolfApplied) ? 1 : 0;
    rows += RegisterScript<AuraRemoveHook>(registry, GHOST_WOLF, &GhostWolfRemoved) ? 1 : 0;
    return rows;
}
