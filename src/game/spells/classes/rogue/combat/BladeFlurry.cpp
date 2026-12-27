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

#include "spells/classes/rogue/combat/BladeFlurry.h"
#include "spells/data/SpellMgr.h"

#include "entities/unit/Unit.h"
#include "entities/unit/UnitCombat.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/hooks/Register.h"

namespace
{
    typedef SpellHandlerOutcome<SpellAuraProcResult> ProcOutcome;

    /// The first effect of either Blade Flurry: a white swing or melee ability of the holder that landed and dealt
    /// damage casts the copy, with that damage, at one other unfriendly unit close to it; `sparesControlled` leaves out
    /// one that a control which any damage breaks holds. The copy takes that unit's armor and damage-taken percents on
    /// top; it starts no procs, as an aura casts it.
    ProcOutcome StrikeASecondEnemy(OnProcContext& ctx, bool sparesControlled)
    {
        if (ctx.effIndex != EFFECT_INDEX_0)
        {
            return ProcOutcome::Continue();
        }
        if (!(ctx.procEx & (PROC_EX_NORMAL_HIT | PROC_EX_CRITICAL_HIT)) || !ctx.victim || !ctx.damage)
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
        }
        Unit* const other =
            ctx.caster.Combat().SelectRandomUnfriendlyTarget(ctx.victim, ATTACK_DISTANCE, sparesControlled);
        if (!other)
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
        }
        int32 const basePoints[MAX_EFFECT_INDEX] = { int32(ctx.damage), 0, 0 };
        return ProcOutcome::Return(ctx.CastTriggered(*other, Rogue::BLADE_FLURRY_COPY, basePoints)
                                       ? SPELL_AURA_PROC_OK : SPELL_AURA_PROC_FAILED);
    }

    /// 13877: the rogue's spares a controlled enemy.
    ProcOutcome BladeFlurryProc(OnProcContext& ctx)
    {
        return StrikeASecondEnemy(ctx, true);
    }

    /// 33735, which creatures cast with its attack speed: any unfriendly unit close by is struck.
    ProcOutcome CreatureBladeFlurryProc(OnProcContext& ctx)
    {
        return StrikeASecondEnemy(ctx, false);
    }
}

uint32 Rogue::RegisterBladeFlurry(SpellHandlerRegistry& registry)
{
    uint32 rows = RegisterScript<OnProcHook>(registry, Rogue::BLADE_FLURRY, &BladeFlurryProc) ? 1 : 0;
    rows += RegisterScript<OnProcHook>(registry, Rogue::CREATURE_BLADE_FLURRY, &CreatureBladeFlurryProc) ? 1 : 0;
    return rows;
}
