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

#include "spells/classes/deathknight/blood/Butchery.h"
#include "entities/unit/Unit.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/hooks/Register.h"

namespace
{
    typedef SpellHandlerOutcome<SpellAuraProcResult> ProcOutcome;

    uint32 const BUTCHERY_RANKS[] = { 48979, 49483 };
    uint32 const BUTCHERY_RUNIC_POWER = 50163;

    /// The first effect casts the energize at the death knight with its own amount (runic power in tenths); the
    /// regeneration effect keeps its own handler.
    ProcOutcome ButcheryProc(OnProcContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_0)
        {
            return ProcOutcome::Continue();
        }
        int32 const basePoints[MAX_EFFECT_INDEX] = { ctx.triggerAmount, 0, 0 };
        if (!ctx.CastTriggered(ctx.caster, BUTCHERY_RUNIC_POWER, basePoints))
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
        }
        return ProcOutcome::Return(SPELL_AURA_PROC_OK);
    }
}

uint32 DeathKnight::RegisterButchery(SpellHandlerRegistry& registry)
{
    return RegisterRanks<OnProcHook>(registry, BUTCHERY_RANKS, &ButcheryProc);
}
