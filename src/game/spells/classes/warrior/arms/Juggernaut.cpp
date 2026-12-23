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
#include "entities/unit/Unit.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/Register.h"

namespace
{
    /// 65156, the check-proc row: only Mortal Strike (12294) and Slam's hit (50782) may spend the charge, and the
    /// engine's mask test goes on for them. Every other event is refused, Slam's cast (1464) included: its cast end
    /// comes before its hit, and a cast with no class options of its own (Blood Frenzy's 30070 and 46857, a root, a
    /// racial) would pass the engine's mask test and spend the charge before the Mortal Strike.
    SpellHandlerOutcome<bool> JuggernautCheckProc(CheckProcContext& ctx)
    {
        if (Warrior::JuggernautSpendsChargeFrom(ctx.procSpell ? ctx.procSpell->ID : 0))
        {
            return SpellHandlerOutcome<bool>::Continue();
        }
        return SpellHandlerOutcome<bool>::Return(false);
    }
}

uint32 Warrior::RegisterJuggernaut(SpellHandlerRegistry& registry)
{
    return RegisterScript<CheckProcHook>(registry, JUGGERNAUT_CHARGE, &JuggernautCheckProc) ? 1 : 0;
}

bool Warrior::JuggernautSpendsChargeFrom(uint32 spellId)
{
    return spellId == MORTAL_STRIKE || spellId == SLAM_HIT;
}
