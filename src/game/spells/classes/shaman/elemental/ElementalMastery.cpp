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

#include "spells/classes/shaman/elemental/ElementalMastery.h"
#include "entities/unit/Unit.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/Register.h"

namespace
{
    /// Elemental Mastery.
    uint32 const ELEMENTAL_MASTERY = 16166;
    /// The three spells that spend its charge: Lightning Bolt, Chain Lightning and Lava Burst.
    uint32 const LIGHTNING_BOLT = 403;
    uint32 const CHAIN_LIGHTNING = 421;
    uint32 const LAVA_BURST = 51505;

    /// 16166: an event of Lightning Bolt, Chain Lightning or Lava Burst goes on to the engine's checks; every other
    /// event (a shock, Thunderstorm, a melee event) is refused. Continue, never Return(true): the engine's own mask and
    /// cast-end rule still run, and the charge falls at the cast end.
    SpellHandlerOutcome<bool> ElementalMasteryCheck(CheckProcContext& ctx)
    {
        if (ctx.procSpell && Shaman::ElementalMasterySpends(ctx.procSpell->ID))
        {
            return SpellHandlerOutcome<bool>::Continue();
        }
        return SpellHandlerOutcome<bool>::Return(false);
    }
}

uint32 Shaman::RegisterElementalMastery(SpellHandlerRegistry& registry)
{
    return RegisterScript<CheckProcHook>(registry, ELEMENTAL_MASTERY, &ElementalMasteryCheck) ? 1 : 0;
}

bool Shaman::ElementalMasterySpends(uint32 spellId)
{
    return spellId == LIGHTNING_BOLT || spellId == CHAIN_LIGHTNING || spellId == LAVA_BURST;
}
