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

#include "spells/classes/warrior/arms/Juggernaut.h"
#include "spells/classes/warrior/fury/Slam.h"
#include "entities/Unit.h"

namespace
{
    /// 65156, the check-proc row: an event of Slam's cast (1464) is refused, so the charge stays for Slam's hit; any
    /// other event is the engine's to judge (Mortal Strike's cast end spends it, a spell outside its mask does not).
    SpellHandlerOutcome<bool> JuggernautCheckProc(CheckProcContext& ctx)
    {
        if (Warrior::JuggernautKeepsChargeFrom(ctx.procSpell ? ctx.procSpell->ID : 0))
        {
            return SpellHandlerOutcome<bool>::Return(false);
        }
        return SpellHandlerOutcome<bool>::Continue();
    }
}

uint32 Warrior::RegisterJuggernaut(SpellHandlerRegistry& registry)
{
    return RegisterScript<CheckProcHook>(registry, JUGGERNAUT_CHARGE, &JuggernautCheckProc) ? 1 : 0;
}

bool Warrior::JuggernautKeepsChargeFrom(uint32 spellId)
{
    return spellId == SLAM;
}
