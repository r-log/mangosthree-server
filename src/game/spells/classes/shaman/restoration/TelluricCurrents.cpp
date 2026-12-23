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

#include "spells/classes/shaman/restoration/TelluricCurrents.h"
#include "entities/unit/Unit.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/hooks/Register.h"

#include <cstdint>

namespace
{
    typedef SpellHandlerOutcome<SpellAuraProcResult> ProcOutcome;

    /// Telluric Currents, ranks 1 and 2: effect 0 is the dummy that holds the percent and procs.
    uint32 const TELLURIC_CURRENTS_RANKS[] = { 82984, 82988 };
    /// The energize the proc casts at the shaman: base 0 in the client's data, not scaled.
    uint32 const TELLURIC_ENERGIZE = 82987;

    /// 82984, 82988 effect 0, on a Lightning Bolt hit with damage: the shaman gains the rank's percent of the damage as
    /// mana. Another effect of the talent is left to the engine.
    ProcOutcome TelluricCurrentsProc(OnProcContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_0)
        {
            return ProcOutcome::Continue();
        }
        int32 const mana = Shaman::TelluricMana(ctx.triggerAmount, ctx.damage);
        if (mana <= 0)
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
        }
        int32 const points[MAX_EFFECT_INDEX] = { mana, 0, 0 };
        bool const cast = ctx.CastTriggered(ctx.caster, TELLURIC_ENERGIZE, points);
        return ProcOutcome::Return(cast ? SPELL_AURA_PROC_OK : SPELL_AURA_PROC_FAILED);
    }
}

uint32 Shaman::RegisterTelluricCurrents(SpellHandlerRegistry& registry)
{
    return RegisterRanks<OnProcHook>(registry, TELLURIC_CURRENTS_RANKS, &TelluricCurrentsProc);
}

int32 Shaman::TelluricMana(int32 percent, uint32 damage)
{
    if (percent <= 0 || damage == 0)
    {
        return 0;
    }
    return int32(int64_t(damage) * percent / 100);
}
