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


#include "spells/classes/druid/feral/Enrage.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/AuraRemoveHook.h"
#include "spells/hooks/Register.h"

namespace
{
    uint32 const ENRAGE = 5229;
    uint32 const KING_OF_THE_JUNGLE_DAMAGE = 51185;
    uint32 const SET_TIER_10_FOUR = 70726;
    uint32 const ENRAGED_DEFENSE = 70725;               ///< the set's less damage taken, for Enrage's time

    SpellHandlerOutcome<void> EnrageApplied(AuraApplyContext& ctx)
    {
        if (ctx.real && !ctx.target.IsLoading() && ctx.target.Auras().HasAura(SET_TIER_10_FOUR))
        {
            ctx.CastTriggeredFrom(ctx.target, ctx.target, ENRAGED_DEFENSE);
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    SpellHandlerOutcome<void> EnrageRemoved(AuraRemoveContext& ctx)
    {
        ctx.RemoveAura(ctx.target, KING_OF_THE_JUNGLE_DAMAGE);
        ctx.RemoveAura(ctx.target, ENRAGED_DEFENSE);
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Druid::RegisterEnrage(SpellHandlerRegistry& registry)
{
    uint32 rows = RegisterScript<AuraApplyHook>(registry, ENRAGE, &EnrageApplied) ? 1 : 0;
    rows += RegisterScript<AuraRemoveHook>(registry, ENRAGE, &EnrageRemoved) ? 1 : 0;
    return rows;
}
