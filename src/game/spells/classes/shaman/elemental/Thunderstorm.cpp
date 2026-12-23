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

#include "spells/classes/shaman/elemental/Thunderstorm.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "spells/hooks/AfterHitHook.h"
#include "spells/hooks/PreHitHook.h"
#include "spells/hooks/Register.h"

namespace
{
    /// Thunderstorm: effect 0 damages the enemies around the shaman, effect 2 knocks them back.
    uint32 const THUNDERSTORM = 51490;
    /// The slow a hit enemy takes: -40 percent movement speed for 5 s.
    uint32 const THUNDERSTORM_SLOW = 100955;
    /// Glyph of Thunderstorm: the cast no longer knocks back or slows.
    uint32 const THUNDERSTORM_GLYPH = 62132;

    /// 51490, after a hit: the shaman casts the slow at an enemy the damage hit, unless he holds the glyph.
    SpellHandlerOutcome<void> ThunderstormSlow(AfterHitContext& ctx)
    {
        if (ctx.heal || !Shaman::ThunderstormSlows(ctx.caster.Auras().HasAura(THUNDERSTORM_GLYPH)))
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        ctx.CastTriggered(ctx.target, THUNDERSTORM_SLOW);
        return SpellHandlerOutcome<void>::Continue();
    }

    /// 51490, before each unit's hit: with the glyph held the knock-back (effect 2) is taken off the hit; the damage and
    /// the energize go on. Effect 2 shares effect 0's target list (both target the enemies around him), which the engine
    /// fills once, so the knock-back is skipped per unit here and not by a target row.
    SpellHandlerOutcome<void> ThunderstormKnockBack(PreHitContext& ctx)
    {
        if (!Shaman::ThunderstormKnocks(ctx.caster.Auras().HasAura(THUNDERSTORM_GLYPH)))
        {
            ctx.SkipEffect(EFFECT_INDEX_2);
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Shaman::RegisterThunderstorm(SpellHandlerRegistry& registry)
{
    uint32 rows = 0;
    rows += RegisterScript<AfterHitHook>(registry, THUNDERSTORM, &ThunderstormSlow) ? 1 : 0;
    rows += RegisterScript<PreHitHook>(registry, THUNDERSTORM, &ThunderstormKnockBack) ? 1 : 0;
    return rows;
}

bool Shaman::ThunderstormSlows(bool glyph)
{
    return !glyph;
}

bool Shaman::ThunderstormKnocks(bool glyph)
{
    return !glyph;
}
