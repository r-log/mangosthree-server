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

#include "spells/classes/warlock/destruction/Backdraft.h"
#include "data/dbc/DBCStructure.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/Register.h"

namespace
{
    uint32 const SHADOW_BOLT = 686;

    /// Backdraft's buff, ranks 1 to 3.
    uint32 const BACKDRAFT_BUFFS[] = { 54274, 54276, 54277 };

    /// An instant Shadow Bolt leaves the charges; every other event goes on to the engine's own tests.
    SpellHandlerOutcome<bool> BackdraftCheckProc(CheckProcContext& ctx)
    {
        if (ctx.procSpell && ctx.procSpell->ID == SHADOW_BOLT && !Warlock::CastHadTime(ctx.owner, *ctx.procSpell))
        {
            return SpellHandlerOutcome<bool>::Return(false);
        }
        return SpellHandlerOutcome<bool>::Continue();
    }
}

uint32 Warlock::RegisterBackdraft(SpellHandlerRegistry& registry)
{
    return RegisterRanks<CheckProcHook>(registry, BACKDRAFT_BUFFS, &BackdraftCheckProc);
}
