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

#include "spells/classes/deathknight/frost/PathOfFrost.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/AuraRemoveHook.h"
#include "spells/hooks/Register.h"

namespace
{
    /// The death knight's own Path of Frost, with the glyph, puts the safe fall on him. The area aura on his party
    /// carries none.
    SpellHandlerOutcome<void> PathOfFrostApplied(AuraApplyContext& ctx)
    {
        if (ctx.real && ctx.caster == &ctx.target &&
            ctx.target.Auras().HasAura(DeathKnight::GLYPH_OF_PATH_OF_FROST))
        {
            ctx.CastTriggered(ctx.target, DeathKnight::PATH_OF_FROST_SAFE_FALL);
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// The safe fall goes with his Path of Frost.
    SpellHandlerOutcome<void> PathOfFrostRemoved(AuraRemoveContext& ctx)
    {
        if (ctx.caster == &ctx.target)
        {
            ctx.RemoveAura(ctx.target, DeathKnight::PATH_OF_FROST_SAFE_FALL);
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 DeathKnight::RegisterPathOfFrost(SpellHandlerRegistry& registry)
{
    uint32 rows = 0;
    rows += RegisterScript<AuraApplyHook>(registry, PATH_OF_FROST, &PathOfFrostApplied) ? 1 : 0;
    rows += RegisterScript<AuraRemoveHook>(registry, PATH_OF_FROST, &PathOfFrostRemoved) ? 1 : 0;
    return rows;
}
