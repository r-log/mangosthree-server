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

#include "spells/classes/warlock/destruction/ImprovedSoulFire.h"
#include "entities/unit/Unit.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/hooks/Register.h"

namespace
{
    /// Improved Soul Fire's two ranks: the first effect is a dummy aura that holds the percent (4 and 8).
    uint32 const IMPROVED_SOUL_FIRE[] = { 18119, 18120 };

    /// The buff: the damage done of the Fire and Shadow schools raised by the percent, for 20 s.
    uint32 const SOUL_FIRE_BUFF = 85383;

    typedef SpellHandlerOutcome<SpellAuraProcResult> ProcOutcome;

    /// 18119, 18120: Improved Soul Fire: the on-proc row. CANT_TRIGGER for an effect but the first (the data's other
    /// effects have no aura, which the engine never reaches a row for). Soul Fire's hit, the one event the world's proc
    /// row lets through after its roll at the spell's chance, casts the buff at the warlock himself, triggered by the
    /// aura, with the aura's value (4 or 8) as the points of the buff's one effect. FAILED when the aura holds no value;
    /// OK once the cast is made. Return: the engine's dummy handler, which casts nothing for the aura, does not run.
    ProcOutcome ImprovedSoulFireProcs(OnProcContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_0)
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_CANT_TRIGGER);
        }
        if (ctx.triggerAmount <= 0)
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
        }
        int32 const basePoints[MAX_EFFECT_INDEX] = { ctx.triggerAmount, 0, 0 };
        return ProcOutcome::Return(ctx.CastTriggered(ctx.caster, SOUL_FIRE_BUFF, basePoints) ? SPELL_AURA_PROC_OK
                                                                                            : SPELL_AURA_PROC_FAILED);
    }
}

uint32 Warlock::RegisterImprovedSoulFire(SpellHandlerRegistry& registry)
{
    return RegisterRanks<OnProcHook>(registry, IMPROVED_SOUL_FIRE, &ImprovedSoulFireProcs);
}
