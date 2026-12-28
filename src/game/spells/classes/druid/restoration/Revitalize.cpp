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


#include "spells/classes/druid/restoration/Revitalize.h"
#include "data/dbc/DBCStructure.h"
#include "entities/unit/Unit.h"
#include "spells/classes/ClassScripts.h"
#include "spells/data/SpellMgr.h"
#include "spells/hooks/AfterCastHook.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/Register.h"

#include <algorithm>

namespace
{
    uint32 const REVITALIZE[] = { 48539, 48544 };
    uint32 const LIFEBLOOMS[] = { 33763, 94447 };
    uint32 const REJUVENATION = 774;
    uint32 const JUMPED_REJUVENATION = 70691;       ///< the tier 10 set's jump
    uint32 const REPLENISHMENT = 57669;

    SpellHandlerOutcome<bool> RevitalizeFromTicks(CheckProcContext& ctx)
    {
        uint32 const spell = ctx.procSpell ? ctx.procSpell->ID : 0;
        return SpellHandlerOutcome<bool>::Return(
            Druid::TickOf(spell, ctx.procEx, { REJUVENATION, JUMPED_REJUVENATION, LIFEBLOOMS[0], LIFEBLOOMS[1] }));
    }

    SpellHandlerOutcome<void> LifebloomCast(AfterCastContext& ctx)
    {
        Druid::GrantReplenishment(ctx.caster);
        return SpellHandlerOutcome<void>::Continue();
    }
}

bool Druid::TickOf(uint32 procSpell, uint32 procEx, std::initializer_list<uint32> spells)
{
    return (procEx & PROC_EX_PERIODIC_POSITIVE) != 0 &&
           std::find(spells.begin(), spells.end(), procSpell) != spells.end();
}

void Druid::GrantReplenishment(Unit& druid)
{
    if (ClassScripts::HeldRank(druid, { REVITALIZE[1], REVITALIZE[0] }))
    {
        druid.CastSpell(&druid, REPLENISHMENT, true);
    }
}

uint32 Druid::RegisterRevitalize(SpellHandlerRegistry& registry)
{
    uint32 rows = RegisterRanks<CheckProcHook>(registry, REVITALIZE, &RevitalizeFromTicks);
    rows += RegisterRanks<AfterCastHook>(registry, LIFEBLOOMS, &LifebloomCast);
    return rows;
}
