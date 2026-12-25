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

#include "spells/classes/deathknight/frost/KillingMachine.h"
#include "spells/classes/deathknight/blood/DeathEater.h"
#include "data/dbc/DBCStructure.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/hooks/Register.h"

namespace
{
    /// 51124: the off-hand strike's cast ends before the main hand's hit, so it does not take the buff.
    SpellHandlerOutcome<bool> KillingMachineCheckProc(CheckProcContext& ctx)
    {
        if (ctx.procSpell && DeathKnight::IsOffHandStrike(*ctx.procSpell))
        {
            return SpellHandlerOutcome<bool>::Return(false);
        }
        return SpellHandlerOutcome<bool>::Continue();
    }

    /// 51124: the strike's cast takes the buff. The cast keeps the critical chance for its own hit.
    SpellHandlerOutcome<SpellAuraProcResult> KillingMachineSpent(OnProcContext& ctx)
    {
        ctx.aura.Remove(AURA_REMOVE_BY_DEFAULT);            // nothing of the holder is touched after this
        return SpellHandlerOutcome<SpellAuraProcResult>::Return(SPELL_AURA_PROC_OK);
    }
}

uint32 DeathKnight::RegisterKillingMachine(SpellHandlerRegistry& registry)
{
    uint32 rows = RegisterScript<CheckProcHook>(registry, KILLING_MACHINE_BUFF, &KillingMachineCheckProc) ? 1 : 0;
    rows += RegisterScript<OnProcHook>(registry, KILLING_MACHINE_BUFF, &KillingMachineSpent) ? 1 : 0;
    return rows;
}
