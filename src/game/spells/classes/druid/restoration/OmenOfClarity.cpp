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


#include "spells/classes/druid/restoration/OmenOfClarity.h"
#include "spells/classes/shared/FreeCast.h"
#include "data/dbc/DBCStructure.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/Register.h"

namespace
{
    uint32 const OMEN_OF_CLARITY = 16864;
    uint32 const CLEARCASTING = 16870;
    uint32 const MANGLE_CAT = 33876;                ///< what a Feral druid knows
    uint32 const RAVAGE_STAMPEDE = 81170;           ///< Ravage!, never spends Clearcasting (hotfix of November 2010)
    uint32 const TIER_10_BALANCE_TWO = 70718;       ///< Item - Druid T10 Balance 2P Bonus
    uint32 const OMEN_OF_DOOM = 70721;

    /// A melee event is an auto-attack. Any other goes on to the engine's own tests.
    SpellHandlerOutcome<bool> OmenFromSwings(CheckProcContext& ctx)
    {
        if (!ctx.procSpell && !ctx.owner.HasSpell(MANGLE_CAT))
        {
            return SpellHandlerOutcome<bool>::Return(false);
        }
        return SpellHandlerOutcome<bool>::Continue();
    }

    /// A refused event spends nothing; the engine's class mask test follows for every other.
    SpellHandlerOutcome<bool> KeepClearcasting(CheckProcContext& ctx)
    {
        if (!Shared::FreeCastSpendsOn(ctx.procSpell) || (ctx.procSpell && ctx.procSpell->ID == RAVAGE_STAMPEDE))
        {
            return SpellHandlerOutcome<bool>::Return(false);
        }
        return SpellHandlerOutcome<bool>::Continue();
    }

    /// Gaining Clearcasting with the tier 10 bonus gives Omen of Doom. A holder loaded at login is not a gain.
    SpellHandlerOutcome<void> OmenOfDoom(AuraApplyContext& ctx)
    {
        if (ctx.real && !ctx.target.IsLoading() && ctx.target.Auras().HasAura(TIER_10_BALANCE_TWO))
        {
            ctx.CastTriggered(ctx.target, OMEN_OF_DOOM);
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Druid::RegisterOmenOfClarity(SpellHandlerRegistry& registry)
{
    uint32 rows = RegisterScript<CheckProcHook>(registry, OMEN_OF_CLARITY, &OmenFromSwings) ? 1 : 0;
    rows += RegisterScript<CheckProcHook>(registry, CLEARCASTING, &KeepClearcasting) ? 1 : 0;
    rows += RegisterScript<AuraApplyHook>(registry, CLEARCASTING, &OmenOfDoom) ? 1 : 0;
    return rows;
}
