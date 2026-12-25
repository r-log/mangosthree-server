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

#include "spells/classes/deathknight/frost/PillarOfFrost.h"
#include "data/dbc/SharedDefines.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/AuraRemoveHook.h"
#include "spells/hooks/Register.h"

namespace
{
    /// The effects that move a unit and carry no mechanic, which the mechanic mask cannot refuse.
    uint32 const FORCED_MOVES[] =
    {
        SPELL_EFFECT_KNOCK_BACK, SPELL_EFFECT_PLAYER_PULL, SPELL_EFFECT_KNOCKBACK_FROM_POSITION,
        SPELL_EFFECT_GRAVITY_PULL
    };

    /// Each removal takes off one entry that Pillar of Frost added, so there is one call for each entry added.
    void RefuseForcedMoves(Unit& knight, bool apply)
    {
        for (uint32 const effect : FORCED_MOVES)
        {
            knight.Auras().ApplySpellImmune(DeathKnight::PILLAR_OF_FROST, IMMUNITY_EFFECT, effect, apply);
        }
    }

    SpellHandlerOutcome<void> PillarApplied(AuraApplyContext& ctx)
    {
        if (ctx.real)
        {
            RefuseForcedMoves(ctx.target, true);
            if (ctx.target.Auras().HasAura(DeathKnight::GLYPH_OF_PILLAR_OF_FROST))
            {
                ctx.CastTriggered(ctx.target, DeathKnight::PILLAR_OF_FROST_GLYPHED);
            }
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// 58635: the glyph applied while Pillar of Frost is on him. At login his saved auras come before his glyphs, so
    /// Pillar of Frost's own apply did not see the glyph, and 90259 has aged by the time he was away.
    SpellHandlerOutcome<void> GlyphApplied(AuraApplyContext& ctx)
    {
        if (ctx.real && ctx.target.Auras().HasAura(DeathKnight::PILLAR_OF_FROST))
        {
            ctx.CastTriggered(ctx.target, DeathKnight::PILLAR_OF_FROST_GLYPHED);
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    SpellHandlerOutcome<void> PillarRemoved(AuraRemoveContext& ctx)
    {
        RefuseForcedMoves(ctx.target, false);
        ctx.RemoveAura(ctx.target, DeathKnight::PILLAR_OF_FROST_GLYPHED);
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 DeathKnight::RegisterPillarOfFrost(SpellHandlerRegistry& registry)
{
    uint32 rows = 0;
    rows += RegisterScript<AuraApplyHook>(registry, PILLAR_OF_FROST, &PillarApplied) ? 1 : 0;
    rows += RegisterScript<AuraRemoveHook>(registry, PILLAR_OF_FROST, &PillarRemoved) ? 1 : 0;
    rows += RegisterScript<AuraApplyHook>(registry, GLYPH_OF_PILLAR_OF_FROST, &GlyphApplied) ? 1 : 0;
    return rows;
}
