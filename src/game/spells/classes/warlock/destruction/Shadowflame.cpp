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

#include "spells/classes/warlock/destruction/Shadowflame.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "spells/hooks/AfterHitHook.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/AuraRemoveHook.h"
#include "spells/hooks/Register.h"

namespace
{
    /// Shadowflame: the cone's hit and the damage over time it leaves.
    uint32 const SHADOWFLAME = 47897;
    uint32 const SHADOWFLAME_DOT = 47960;
    uint32 const SHADOWFLAME_IDS[] = { SHADOWFLAME };
    uint32 const SHADOWFLAME_DOT_IDS[] = { SHADOWFLAME_DOT };

    /// Glyph of Shadowflame, a dummy aura on the warlock, and the slow its damage over time lays on its unit.
    uint32 const GLYPH_OF_SHADOWFLAME = 63310;
    uint32 const SHADOWSNARE = 63311;

    /// 47897: a hit that dealt damage to a unit it left alive puts the damage over time on it, cast by the warlock.
    SpellHandlerOutcome<void> ShadowflameHit(AfterHitContext& ctx)
    {
        if (!ctx.heal && ctx.target.IsAlive())
        {
            ctx.CastTriggered(ctx.target, SHADOWFLAME_DOT);
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// 47960: the damage over time as it lands (not the call before its stacking checks). With Glyph of Shadowflame on its
    /// caster, the unit casts Shadowsnare at itself for him.
    SpellHandlerOutcome<void> ShadowflameDotApplied(AuraApplyContext& ctx)
    {
        if (ctx.real && ctx.caster && ctx.caster->Auras().HasAura(GLYPH_OF_SHADOWFLAME))
        {
            ctx.CastTriggered(ctx.target, SHADOWSNARE);
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// 47960: the damage over time taken off, however it ends but with its unit's deletion. The Shadowsnare its caster put
    /// on the unit goes with it; another warlock's stays.
    SpellHandlerOutcome<void> ShadowflameDotRemoved(AuraRemoveContext& ctx)
    {
        ctx.RemoveAuraOfCaster(ctx.target, SHADOWSNARE);
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Warlock::RegisterShadowflame(SpellHandlerRegistry& registry)
{
    return RegisterRanks<AfterHitHook>(registry, SHADOWFLAME_IDS, &ShadowflameHit) +
           RegisterRanks<AuraApplyHook>(registry, SHADOWFLAME_DOT_IDS, &ShadowflameDotApplied) +
           RegisterRanks<AuraRemoveHook>(registry, SHADOWFLAME_DOT_IDS, &ShadowflameDotRemoved);
}
