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

#include "spells/classes/shaman/enhancement/PrimalWisdom.h"
#include "spells/data/SpellMgr.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/Register.h"

namespace
{
    /// Primal Wisdom: the talent's passive, which triggers 63375.
    uint32 const PRIMAL_WISDOM = 51522;

    /// Stormstrike (the cast, which deals no damage) and its two weapon hits.
    uint32 const STORMSTRIKE = 17364;
    uint32 const STORMSTRIKE_MAIN_HAND = 32175;
    uint32 const STORMSTRIKE_OFF_HAND = 32176;

    /// Lava Lash and Primal Strike.
    uint32 const LAVA_LASH = 60103;
    uint32 const PRIMAL_STRIKE = 73899;

    /// 51522: a hit of the four admitted abilities answers true, past the aura's mask; Stormstrike's own event and the
    /// cast end of a hit answer false; every other event is left to the engine's mask.
    SpellHandlerOutcome<bool> PrimalWisdomCheck(CheckProcContext& ctx)
    {
        uint32 const procSpell = ctx.procSpell ? ctx.procSpell->ID : 0;
        bool const castEnd = (ctx.procEx & PROC_EX_CAST_END) != 0;
        if (Shaman::PrimalWisdomAdmits(procSpell, castEnd))
        {
            return SpellHandlerOutcome<bool>::Return(true);
        }
        if (Shaman::PrimalWisdomRefuses(procSpell, castEnd))
        {
            return SpellHandlerOutcome<bool>::Return(false);
        }
        return SpellHandlerOutcome<bool>::Continue();
    }
}

uint32 Shaman::RegisterPrimalWisdom(SpellHandlerRegistry& registry)
{
    return RegisterScript<CheckProcHook>(registry, PRIMAL_WISDOM, &PrimalWisdomCheck) ? 1 : 0;
}

bool Shaman::PrimalWisdomAdmits(uint32 procSpell, bool castEnd)
{
    if (castEnd)
    {
        return false;
    }
    return procSpell == STORMSTRIKE_MAIN_HAND || procSpell == STORMSTRIKE_OFF_HAND || procSpell == LAVA_LASH ||
           procSpell == PRIMAL_STRIKE;
}

bool Shaman::PrimalWisdomRefuses(uint32 procSpell, bool castEnd)
{
    if (procSpell == STORMSTRIKE)
    {
        return true;
    }
    return castEnd && (procSpell == STORMSTRIKE_MAIN_HAND || procSpell == STORMSTRIKE_OFF_HAND || procSpell == LAVA_LASH ||
                       procSpell == PRIMAL_STRIKE);
}
