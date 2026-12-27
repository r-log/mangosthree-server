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

#include "spells/classes/hunter/survival/ImprovedSerpentSting.h"
#include "data/dbc/DBCStores.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitCombat.h"
#include "spells/data/SpellMgr.h"
#include "spells/hooks/PreHitHook.h"
#include "spells/hooks/Register.h"

#include <algorithm>
#include <cstdint>

namespace
{
    uint32 const SERPENT_STING = 1978;
    uint32 const SPREAD_STING_6S = 88453;
    uint32 const SPREAD_STING_9S = 88466;
    uint32 const IMPROVED_HIT = 83077;

    /// The ticks of a full sting: 1978's duration over its period in the client, for each of the three stings.
    int32 FullStingTicks()
    {
        SpellEntry const* sting = sSpellStore.LookupEntry(SERPENT_STING);
        SpellEffectEntry const* tick = sting ? sting->GetSpellEffect(EFFECT_INDEX_0) : NULL;
        return tick && tick->EffectAuraPeriod ? GetSpellDuration(sting) / int32(tick->EffectAuraPeriod) : 0;
    }

    SpellHandlerOutcome<void> ImprovedStingPreHit(PreHitContext& ctx)
    {
        int32 const percent = Hunter::HeldRankAmount(ctx.caster, { 82834, 19464 }, EFFECT_INDEX_0);
        if (percent <= 0)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        // the tick the sting's own aura will have, reckoned as the aura reckons it
        int32 const base = ctx.caster.Combat().CalculateSpellDamage(&ctx.target, &ctx.spell, EFFECT_INDEX_0);
        uint32 const tick = ctx.caster.Combat().MeleeDamageBonusDone(&ctx.target, uint32(std::max(base, 0)),
                                                                     RANGED_ATTACK, &ctx.spell, DOT, 1);
        int32 const basePoints[MAX_EFFECT_INDEX] =
            { Hunter::ImprovedStingHit(int32(tick), FullStingTicks(), percent), 0, 0 };
        if (basePoints[EFFECT_INDEX_0] > 0)
        {
            ctx.CastTriggered(ctx.target, IMPROVED_HIT, basePoints);
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

int32 Hunter::ImprovedStingHit(int32 tick, int32 ticks, int32 percent)
{
    if (tick <= 0 || ticks <= 0 || percent <= 0)
    {
        return 0;
    }
    // the full sting is held to int32 first, so that the percent of it cannot leave int64
    int64 const whole = std::min<int64>(int64(tick) * ticks, INT32_MAX);
    return int32(std::min<int64>(whole * percent / 100, INT32_MAX));
}

uint32 Hunter::RegisterImprovedSerpentSting(SpellHandlerRegistry& registry)
{
    uint32 rows = 0;
    for (uint32 sting : { SERPENT_STING, SPREAD_STING_6S, SPREAD_STING_9S })
    {
        rows += RegisterScript<PreHitHook>(registry, sting, &ImprovedStingPreHit) ? 1 : 0;
    }
    return rows;
}
