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

#include "spells/classes/rogue/combat/Sprint.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/AuraRemoveHook.h"
#include "spells/hooks/Register.h"

namespace
{
    uint32 const SPRINT = 2983;
    uint32 const GLYPH_OF_BLURRED_SPEED = 58039;
    uint32 const SPRINT_WATER_WALK = 61922;

    /// Cast as triggered by Sprint's aura: the two share an icon, and a triggering and a triggered aura never take
    /// each other off.
    SpellHandlerOutcome<void> SprintApply(AuraApplyContext& ctx)
    {
        if (ctx.real && ctx.target.Auras().HasAura(GLYPH_OF_BLURRED_SPEED))
        {
            ctx.CastTriggeredByAura(ctx.target, ctx.target, SPRINT_WATER_WALK, EFFECT_INDEX_0);
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    SpellHandlerOutcome<void> SprintRemove(AuraRemoveContext& ctx)
    {
        ctx.RemoveAuraOfCaster(ctx.target, SPRINT_WATER_WALK);
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Rogue::RegisterSprint(SpellHandlerRegistry& registry)
{
    uint32 rows = RegisterScript<AuraApplyHook>(registry, SPRINT, &SprintApply) ? 1 : 0;
    rows += RegisterScript<AuraRemoveHook>(registry, SPRINT, &SprintRemove) ? 1 : 0;
    return rows;
}
