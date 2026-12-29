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

#include "spells/classes/druid/restoration/LivingSeed.h"
#include "entities/unit/Unit.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/hooks/Register.h"

namespace
{
    uint32 const LIVING_SEED[] = { 48496, 48499, 48500 };
    uint32 const SEED = 48504;
    uint32 const BLOOM = 48503;

    typedef SpellHandlerOutcome<SpellAuraProcResult> ProcOutcome;

    /// The talent's proc: the seed on the healed unit.
    ProcOutcome PlantSeed(OnProcContext& ctx)
    {
        int32 points[MAX_EFFECT_INDEX] = { Druid::SeedAmount(ctx.damage, ctx.triggerAmount), 0, 0 };
        if (!ctx.victim || !ctx.CastTriggered(*ctx.victim, SEED, points))
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
        }
        return ProcOutcome::Return(SPELL_AURA_PROC_OK);
    }

    /// The seed's proc: its holder casts the bloom on himself, once the hit it answers is off his health; a cast an
    /// aura triggers is that aura's caster's.
    ProcOutcome BloomSeed(OnProcContext& ctx)
    {
        int32 points[MAX_EFFECT_INDEX] = { ctx.triggerAmount, 0, 0 };
        if (!ctx.CastTriggeredAfterHit(BLOOM, points))
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
        }
        return ProcOutcome::Return(SPELL_AURA_PROC_OK);
    }
}

int32 Druid::SeedAmount(uint32 wholeHeal, int32 percent)
{
    return percent > 0 ? int32(uint64(wholeHeal) * percent / 100) : 0;
}

uint32 Druid::RegisterLivingSeed(SpellHandlerRegistry& registry)
{
    uint32 rows = RegisterRanks<OnProcHook>(registry, LIVING_SEED, &PlantSeed);
    rows += RegisterScript<OnProcHook>(registry, SEED, &BloomSeed) ? 1 : 0;
    return rows;
}
