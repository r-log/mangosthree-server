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

#include "spells/classes/deathknight/frost/HungeringCold.h"
#include "spells/classes/deathknight/frost/ChainsOfIce.h"
#include "data/dbc/DBCStructure.h"
#include "data/dbc/SharedDefines.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/PreHitHook.h"
#include "spells/hooks/Register.h"

namespace
{
    /// Each unit hit takes Frost Fever, before the freeze is put on it.
    SpellHandlerOutcome<void> HungeringColdHit(PreHitContext& ctx)
    {
        ctx.CastTriggered(ctx.target, DeathKnight::FROST_FEVER);
        return SpellHandlerOutcome<void>::Continue();
    }

    /// The freeze's one charge is what damage spends: a disease's damage does not get to it.
    SpellHandlerOutcome<bool> HungeringColdProc(CheckProcContext& ctx)
    {
        uint32 const dispel = ctx.procSpell ? ctx.procSpell->GetDispel() : uint32(DISPEL_NONE);
        return DeathKnight::HungeringColdThaws(dispel) ? SpellHandlerOutcome<bool>::Continue()
                                                       : SpellHandlerOutcome<bool>::Return(false);
    }
}

bool DeathKnight::HungeringColdThaws(uint32 dispel)
{
    return dispel != DISPEL_DISEASE;
}

uint32 DeathKnight::RegisterHungeringCold(SpellHandlerRegistry& registry)
{
    uint32 rows = 0;
    rows += RegisterScript<PreHitHook>(registry, HUNGERING_COLD, &HungeringColdHit) ? 1 : 0;
    rows += RegisterScript<CheckProcHook>(registry, HUNGERING_COLD, &HungeringColdProc) ? 1 : 0;
    return rows;
}
