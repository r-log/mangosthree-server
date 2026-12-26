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

#include "spells/classes/druid/restoration/FuryOfStormrage.h"
#include "data/dbc/DBCStructure.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "spells/data/SpellMgr.h"
#include "spells/hooks/CastStartHook.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/Register.h"

namespace
{
    uint32 const FURY_OF_STORMRAGE_RANKS[] = { 17104, 24943 };
    uint32 const INSTANT_STARFIRE = 81093;
    uint32 const WRATH = 5176;
    uint32 const STARFIRE = 2912;

    /// The client's class mask does not hold Wrath, so the script answers for it.
    SpellHandlerOutcome<bool> FuryCheck(CheckProcContext& ctx)
    {
        return SpellHandlerOutcome<bool>::Return(ctx.procSpell && ctx.procSpell->ID == WRATH &&
                                                 (ctx.procEx & (PROC_EX_NORMAL_HIT | PROC_EX_CRITICAL_HIT)) != 0);
    }

    /// A Starfire begun before the proc has a cast time and keeps the buff.
    SpellHandlerOutcome<void> StarfireStarts(CastStartContext& ctx)
    {
        if (ctx.castTimeMs == 0)
        {
            ctx.caster.Auras().RemoveAurasDueToSpell(INSTANT_STARFIRE);
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Druid::RegisterFuryOfStormrage(SpellHandlerRegistry& registry)
{
    uint32 rows = RegisterRanks<CheckProcHook>(registry, FURY_OF_STORMRAGE_RANKS, &FuryCheck);
    rows += RegisterScript<CastStartHook>(registry, STARFIRE, &StarfireStarts) ? 1 : 0;
    return rows;
}
