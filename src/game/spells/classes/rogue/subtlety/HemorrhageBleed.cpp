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

#include "spells/classes/rogue/subtlety/HemorrhageBleed.h"
#include "spells/classes/rogue/Rogue.h"
#include "data/dbc/DBCStores.h"
#include "data/dbc/DBCStructure.h"
#include "entities/unit/Unit.h"
#include "spells/data/SpellMgr.h"
#include "spells/hooks/AfterHitHook.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/Register.h"

namespace
{
    uint32 const HEMORRHAGE = 16511;
    uint32 const HEMORRHAGE_BLEED = 89775;
    uint32 const GLYPH_OF_HEMORRHAGE = 56807;

    /// 16511, on a landed hit of a rogue who holds the glyph: the bleed, its ticks a share of what the hit dealt after
    /// absorbs. Cast as triggered by 16511, so that its debuff and the bleed also stand by the trigger rule.
    SpellHandlerOutcome<void> HemorrhageAfterHit(AfterHitContext& ctx)
    {
        int32 const percent = Rogue::HeldRankAmount(ctx.caster, { GLYPH_OF_HEMORRHAGE }, EFFECT_INDEX_0);
        SpellEntry const* const bleed = sSpellStore.LookupEntry(HEMORRHAGE_BLEED);
        SpellEffectEntry const* const effect = bleed ? bleed->GetSpellEffect(EFFECT_INDEX_0) : NULL;
        if (!percent || !effect || !effect->EffectAuraPeriod || !ctx.target.IsAlive())
        {
            return SpellHandlerOutcome<void>::Return();
        }
        uint32 const ticks = uint32(GetSpellDuration(bleed)) / effect->EffectAuraPeriod;
        int32 const points[MAX_EFFECT_INDEX] = { Rogue::HemorrhageBleedTick(ctx.amount, percent, ticks), 0, 0 };
        // a base point of 0 would keep the spell's own value: a part of a point is no bleed
        if (points[0] > 0)
        {
            ctx.CastTriggered(ctx.target, HEMORRHAGE_BLEED, points);
        }
        return SpellHandlerOutcome<void>::Return();
    }

    /// The glyph names the bleed as its trigger in the client data, which would cast it at its own points, also for a
    /// hit absorbed whole; the bleed comes with the hit instead.
    SpellHandlerOutcome<bool> GlyphNeverProcs(CheckProcContext& /*ctx*/)
    {
        return SpellHandlerOutcome<bool>::Return(false);
    }
}

uint32 Rogue::RegisterHemorrhageBleed(SpellHandlerRegistry& registry)
{
    uint32 rows = RegisterScript<AfterHitHook>(registry, HEMORRHAGE, &HemorrhageAfterHit) ? 1 : 0;
    rows += RegisterScript<CheckProcHook>(registry, GLYPH_OF_HEMORRHAGE, &GlyphNeverProcs) ? 1 : 0;
    return rows;
}

int32 Rogue::HemorrhageBleedTick(uint32 damage, int32 percent, uint32 ticks)
{
    if (!ticks || percent <= 0)
    {
        return 0;
    }
    uint64 const whole = uint64(100) * ticks;
    return int32((uint64(damage) * uint32(percent) + whole / 2) / whole);
}
