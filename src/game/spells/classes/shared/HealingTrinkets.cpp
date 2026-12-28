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

#include "spells/classes/shared/HealingTrinkets.h"
#include "data/dbc/DBCStructure.h"
#include "spells/data/SpellMgr.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/Register.h"

namespace
{
    /// Darkmoon Card: Tsunami, Fall of Mortality and its heroic twin.
    uint32 const TRINKETS[] = { 89183, 91186, 92333 };

    SpellHandlerOutcome<bool> CheckHealingTrinket(CheckProcContext& ctx)
    {
        if (!Shared::HealingTrinketHears(ctx.procFlag, ctx.procEx))
        {
            return SpellHandlerOutcome<bool>::Return(false);
        }
        return SpellHandlerOutcome<bool>::Continue();
    }
}

bool Shared::HealingTrinketHears(uint32 procFlag, uint32 procEx)
{
    return !(procFlag & PROC_FLAG_ON_DO_PERIODIC) || (procEx & PROC_EX_PERIODIC_POSITIVE);
}

uint32 Shared::RegisterHealingTrinkets(SpellHandlerRegistry& registry)
{
    return RegisterRanks<CheckProcHook>(registry, TRINKETS, &CheckHealingTrinket);
}
