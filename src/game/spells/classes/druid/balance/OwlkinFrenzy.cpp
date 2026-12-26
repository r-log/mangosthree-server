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


#include "spells/classes/druid/balance/OwlkinFrenzy.h"
#include "entities/unit/Unit.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/Register.h"

namespace
{
    uint32 const OWLKIN_FRENZY_RANKS[] = { 48389, 48392, 48393 };

    SpellHandlerOutcome<bool> OwlkinFrenzyCheck(CheckProcContext& ctx)
    {
        bool const moonkin = ctx.owner.GetShapeshiftForm() == FORM_MOONKIN;
        return SpellHandlerOutcome<bool>::Return(Druid::StartsFrenzy(moonkin, ctx.damage, ctx.absorbed));
    }
}

bool Druid::StartsFrenzy(bool moonkin, uint32 damage, uint32 absorbed)
{
    return moonkin && (damage || absorbed);
}

uint32 Druid::RegisterOwlkinFrenzy(SpellHandlerRegistry& registry)
{
    uint32 rows = 0;
    for (uint32 rank : OWLKIN_FRENZY_RANKS)
    {
        rows += RegisterScript<CheckProcHook>(registry, rank, &OwlkinFrenzyCheck) ? 1 : 0;
    }
    return rows;
}
