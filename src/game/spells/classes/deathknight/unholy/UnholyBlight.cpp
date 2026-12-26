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

#include "spells/classes/deathknight/unholy/UnholyBlight.h"
#include "spells/classes/deathknight/unholy/DeathCoil.h"
#include "data/dbc/DBCStores.h"
#include "entities/unit/Unit.h"
#include "spells/data/SpellMgr.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/hooks/Register.h"

namespace
{
    typedef SpellHandlerOutcome<SpellAuraProcResult> ProcOutcome;

    /// 49194: only the damage of a Death Coil that left something on an enemy, absorbed or not (the absorbed part is
    /// assumed to count). The coil's heal and the event of the cast itself start nothing.
    SpellHandlerOutcome<bool> UnholyBlightCheckProc(CheckProcContext& ctx)
    {
        bool const coil = ctx.procSpell && ctx.procSpell->ID == DeathKnight::DEATH_COIL_DAMAGE;
        return SpellHandlerOutcome<bool>::Return(coil && ctx.victim && ctx.damage + ctx.absorbed > 0);
    }

    /// Casts Unholy Blight at the coil's target, its tick amount the talent's percent of the coil's damage spread over
    /// the ticks of the client's duration and period. A tick that rounds to 0 (a coil under 50) goes out as the
    /// client's 1.
    ProcOutcome UnholyBlightProc(OnProcContext& ctx)
    {
        SpellEntry const* blight = sSpellStore.LookupEntry(DeathKnight::UNHOLY_BLIGHT);
        SpellEffectEntry const* tick = blight ? blight->GetSpellEffect(EFFECT_INDEX_0) : NULL;
        if (!ctx.victim || !tick || !tick->EffectAuraPeriod)
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
        }
        uint32 const ticks = uint32(GetSpellDuration(blight)) / tick->EffectAuraPeriod;
        int32 const points[MAX_EFFECT_INDEX] =
        {
            DeathKnight::UnholyBlightTick(ctx.damage + ctx.absorbed, ctx.triggerAmount, ticks), 0, 0
        };
        bool const cast = ctx.CastTriggered(*ctx.victim, DeathKnight::UNHOLY_BLIGHT, points);
        return ProcOutcome::Return(cast ? SPELL_AURA_PROC_OK : SPELL_AURA_PROC_FAILED);
    }
}

int32 DeathKnight::UnholyBlightTick(uint32 coil, int32 percent, uint32 ticks)
{
    if (!ticks || percent <= 0)
    {
        return 0;
    }
    uint64 const whole = uint64(ticks) * 100;
    return int32((uint64(coil) * uint32(percent) + whole / 2) / whole);
}

uint32 DeathKnight::RegisterUnholyBlight(SpellHandlerRegistry& registry)
{
    uint32 rows = RegisterScript<CheckProcHook>(registry, UNHOLY_BLIGHT_TALENT, &UnholyBlightCheckProc) ? 1 : 0;
    rows += RegisterScript<OnProcHook>(registry, UNHOLY_BLIGHT_TALENT, &UnholyBlightProc) ? 1 : 0;
    return rows;
}
