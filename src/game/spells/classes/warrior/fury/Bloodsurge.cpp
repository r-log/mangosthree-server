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

#include "spells/classes/warrior/fury/Bloodsurge.h"
#include "spells/classes/warrior/arms/SuddenDeath.h"
#include "spells/classes/warrior/fury/Slam.h"
#include "entities/unit/Unit.h"
#include "spells/hooks/AfterCastHook.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/Register.h"

namespace
{
    /// 46916, the check-proc row: only Slam's own cast (1464) may spend the charge, and the engine's mask test goes on
    /// for it. Every other event is refused: the hits Slam casts (50783 and the other three) change nothing the buff
    /// holds, and a cast with no class options of its own would pass the engine's mask test and take the charge.
    SpellHandlerOutcome<bool> BloodsurgeCheckProc(CheckProcContext& ctx)
    {
        if (Warrior::BloodsurgeSpendsChargeFrom(ctx.procSpell ? ctx.procSpell->ID : 0))
        {
            return SpellHandlerOutcome<bool>::Continue();
        }
        return SpellHandlerOutcome<bool>::Return(false);
    }
}

uint32 Warrior::RegisterBloodsurge(SpellHandlerRegistry& registry)
{
    uint32 rows = 0;
    rows += RegisterScript<CheckProcHook>(registry, BLOODSURGE_BUFF, &BloodsurgeCheckProc) ? 1 : 0;
    rows += RegisterScript<AfterCastHook>(registry, BLOODSURGE_BUFF, &ExtraChargeAfterCast) ? 1 : 0;
    return rows;
}

bool Warrior::BloodsurgeSpendsChargeFrom(uint32 spellId)
{
    return spellId == SLAM;
}
