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

#include "spells/classes/paladin/protection/SacredDuty.h"
#include "spells/data/SpellMgr.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/Register.h"

namespace
{
    /// Sacred Duty's two ranks and the buff they give.
    uint32 const SACRED_DUTY_RANKS[] = { 53709, 53710 };
    uint32 const SACRED_DUTY_BUFF = 85433;

    /// The spells that roll the talent and the one that takes the buff's charge: Judgement, Avenger's Shield and
    /// Shield of the Righteous.
    uint32 const JUDGEMENT = 20271;
    uint32 const AVENGERS_SHIELD = 31935;
    uint32 const SHIELD_OF_THE_RIGHTEOUS = 53600;

    /// Whether the event is a hit that landed: a normal or a critical one.
    bool Landed(uint32 procEx)
    {
        return (procEx & (PROC_EX_NORMAL_HIT | PROC_EX_CRITICAL_HIT)) != 0;
    }

    /// The two ranks, the check.
    SpellHandlerOutcome<bool> DutyCheckProc(CheckProcContext& ctx)
    {
        return SpellHandlerOutcome<bool>::Return(
            Paladin::SacredDutyRolls(ctx.procSpell ? ctx.procSpell->ID : 0, ctx.procEx));
    }

    /// The buff, the check: its charge goes with the landed Shield of the Righteous.
    SpellHandlerOutcome<bool> DutyBuffCheckProc(CheckProcContext& ctx)
    {
        return SpellHandlerOutcome<bool>::Return(
            Paladin::SacredDutyChargeGoes(ctx.procSpell ? ctx.procSpell->ID : 0, ctx.procEx));
    }
}

bool Paladin::SacredDutyRolls(uint32 procSpell, uint32 procEx)
{
    return (procSpell == JUDGEMENT || procSpell == AVENGERS_SHIELD) && Landed(procEx);
}

bool Paladin::SacredDutyChargeGoes(uint32 procSpell, uint32 procEx)
{
    return procSpell == SHIELD_OF_THE_RIGHTEOUS && Landed(procEx);
}

uint32 Paladin::RegisterSacredDuty(SpellHandlerRegistry& registry)
{
    uint32 rows = RegisterRanks<CheckProcHook>(registry, SACRED_DUTY_RANKS, &DutyCheckProc);
    rows += RegisterScript<CheckProcHook>(registry, SACRED_DUTY_BUFF, &DutyBuffCheckProc) ? 1 : 0;
    return rows;
}
