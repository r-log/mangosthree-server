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

#include "spells/classes/shaman/elemental/LavaSurge.h"
#include "spells/data/SpellMgr.h"
#include "entities/unit/Unit.h"
#include "data/dbc/DBCStores.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/hooks/Register.h"

namespace
{
    typedef SpellHandlerOutcome<SpellAuraProcResult> ProcOutcome;

    /// Lava Surge, ranks 1 and 2: a 10 and a 20 percent proc.
    uint32 const LAVA_SURGE[] = { 77755, 77756 };

    /// Flame Shock: the spell whose periodic hits the talent takes.
    uint32 const FLAME_SHOCK = 8050;

    /// Lava Burst: the spell whose cooldown the proc ends.
    uint32 const LAVA_BURST = 51505;

    /// "Lava Surge!": a dummy with no aura, cast at the shaman as the client's cue.
    uint32 const LAVA_SURGE_NOTICE = 77762;

    /// 77755, 77756: the events the talent takes. The aura's own mask is empty, so the row only narrows: Continue for
    /// a periodic hit of Flame Shock, Return(false) for every other event.
    SpellHandlerOutcome<bool> LavaSurgeCheck(CheckProcContext& ctx)
    {
        uint32 const procSpell = ctx.procSpell ? ctx.procSpell->ID : 0;
        if (Shaman::LavaSurgeProcs(procSpell, ctx.procFlag))
        {
            return SpellHandlerOutcome<bool>::Continue();
        }
        return SpellHandlerOutcome<bool>::Return(false);
    }

    /// 77755, 77756 effect 0: Lava Burst's cooldown ends whole and the notice is cast at the shaman. Lava Burst's
    /// cooldown is the spell's own recovery time in the client's data.
    ProcOutcome LavaSurgeProc(OnProcContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_0)
        {
            return ProcOutcome::Continue();
        }
        SpellEntry const* burst = sSpellStore.LookupEntry(LAVA_BURST);
        if (burst)
        {
            ctx.ShortenCooldown(LAVA_BURST, burst->GetRecoveryTime());
        }
        ctx.CastTriggered(ctx.caster, LAVA_SURGE_NOTICE);
        return ProcOutcome::Return(SPELL_AURA_PROC_OK);
    }
}

uint32 Shaman::RegisterLavaSurge(SpellHandlerRegistry& registry)
{
    return RegisterRanks<CheckProcHook>(registry, LAVA_SURGE, &LavaSurgeCheck) +
           RegisterRanks<OnProcHook>(registry, LAVA_SURGE, &LavaSurgeProc);
}

bool Shaman::LavaSurgeProcs(uint32 procSpell, uint32 procFlag)
{
    return procSpell == FLAME_SHOCK && (procFlag & PROC_FLAG_ON_DO_PERIODIC) != 0;
}
