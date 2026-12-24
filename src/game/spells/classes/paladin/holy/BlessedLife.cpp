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

#include "spells/classes/paladin/holy/BlessedLife.h"
#include "spells/data/SpellMgr.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/Register.h"

namespace
{
    /// The talent's two ranks in the 4.3.4 client data.
    uint32 const BLESSED_LIFE_RANKS[] = { 31828, 31829 };

    /// 31828, 31829: the answer of the row is the whole check. The aura has no spell_proc_event row, so an answer of
    /// true skips the class mask of the engine's check, which refuses the class spells that hit the paladin; the
    /// chance was rolled before this row runs.
    SpellHandlerOutcome<bool> BlessedLifeCheckProc(CheckProcContext& ctx)
    {
        return SpellHandlerOutcome<bool>::Return(Paladin::BlessedLifeTakes(ctx.procFlag, ctx.damage, ctx.absorbed));
    }
}

uint32 Paladin::RegisterBlessedLife(SpellHandlerRegistry& registry)
{
    return RegisterRanks<CheckProcHook>(registry, BLESSED_LIFE_RANKS, &BlessedLifeCheckProc);
}

bool Paladin::BlessedLifeTakes(uint32 procFlag, uint32 damage, uint32 absorbed)
{
    if (procFlag & (PROC_FLAG_ON_DO_PERIODIC | PROC_FLAG_ON_TAKE_PERIODIC))
    {
        return false;
    }
    return uint64(damage) + uint64(absorbed) > 0;
}
