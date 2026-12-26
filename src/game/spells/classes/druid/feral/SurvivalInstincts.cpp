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

#include "spells/classes/druid/feral/SurvivalInstincts.h"
#include "entities/unit/Unit.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/AuraRemoveHook.h"
#include "spells/hooks/CheckCastHook.h"
#include "spells/hooks/Register.h"

namespace
{
    uint32 const SURVIVAL_INSTINCTS = 61336;
    uint32 const SURVIVAL_INSTINCTS_REDUCTION = 50322;  ///< the client's -50 percent of all damage taken

    typedef SpellHandlerOutcome<void> Outcome;
    typedef SpellHandlerOutcome<SpellCastResult> CastOutcome;

    CastOutcome SurvivalInstinctsCheck(CheckCastContext& ctx)
    {
        if (ctx.caster.GetTypeId() != TYPEID_PLAYER || !ctx.caster.IsInFeralForm())
        {
            return CastOutcome::Return(SPELL_FAILED_ONLY_SHAPESHIFT);
        }
        return CastOutcome::Continue();
    }

    /// A saved 50322 comes back by itself, so a load casts nothing. Leaving the form afterwards takes nothing off.
    Outcome SurvivalInstinctsApplied(AuraApplyContext& ctx)
    {
        if (ctx.real && !ctx.target.IsLoading() && ctx.target.IsInFeralForm())
        {
            ctx.CastTriggeredFrom(ctx.target, ctx.target, SURVIVAL_INSTINCTS_REDUCTION);
        }
        return Outcome::Continue();
    }

    Outcome SurvivalInstinctsRemoved(AuraRemoveContext& ctx)
    {
        ctx.RemoveAura(ctx.target, SURVIVAL_INSTINCTS_REDUCTION);
        return Outcome::Continue();
    }
}

uint32 Druid::RegisterSurvivalInstincts(SpellHandlerRegistry& registry)
{
    uint32 rows = RegisterScript<CheckCastHook>(registry, SURVIVAL_INSTINCTS, &SurvivalInstinctsCheck) ? 1 : 0;
    rows += RegisterScript<AuraApplyHook>(registry, SURVIVAL_INSTINCTS, &SurvivalInstinctsApplied) ? 1 : 0;
    rows += RegisterScript<AuraRemoveHook>(registry, SURVIVAL_INSTINCTS, &SurvivalInstinctsRemoved) ? 1 : 0;
    return rows;
}
