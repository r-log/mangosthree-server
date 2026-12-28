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

#include "spells/classes/shared/EggShell.h"
#include "data/dbc/DBCStructure.h"
#include "entities/unit/Unit.h"
#include "spells/hooks/AuraRemoveHook.h"
#include "spells/hooks/PeriodicTickHook.h"
#include "spells/hooks/Register.h"

namespace
{
    /// A shield's aura and the two spells that give its wearer mana (the shield's text): one a tick, one when it ends.
    struct Shell
    {
        uint32 aura;
        uint32 tick;
        uint32 end;
    };

    Shell const SHELLS[] = { { 91296, 91306, 91305 }, { 91308, 91311, 91310 } };

    Shell const& ShellOf(uint32 aura)
    {
        return SHELLS[aura == SHELLS[0].aura ? 0 : 1];
    }

    /// Each tick of the dummy periodic: the wearer's mana.
    SpellHandlerOutcome<void> EggShellTick(PeriodicTickContext& ctx)
    {
        if (ctx.caster)
        {
            ctx.CastTriggeredByAura(*ctx.caster, ShellOf(ctx.spell.ID).tick);
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// A shield that ended: taken off by hand, used up, run out or dispelled. The lump. One replaced by a new one, or
    /// gone with its holder's death, logout or map, gives none.
    SpellHandlerOutcome<void> EggShellEnded(AuraRemoveContext& ctx)
    {
        bool const ended = ctx.mode == AURA_REMOVE_BY_CANCEL || ctx.mode == AURA_REMOVE_BY_SHIELD_BREAK ||
                           ctx.mode == AURA_REMOVE_BY_EXPIRE || ctx.mode == AURA_REMOVE_BY_DISPEL;
        if (ended && ctx.caster)
        {
            ctx.CastTriggeredFrom(*ctx.caster, *ctx.caster, ShellOf(ctx.spell.ID).end);
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Shared::RegisterEggShell(SpellHandlerRegistry& registry)
{
    for (Shell const& shell : SHELLS)
    {
        RegisterScript<PeriodicTickHook>(registry, shell.aura, &EggShellTick);
        RegisterScript<AuraRemoveHook>(registry, shell.aura, &EggShellEnded);
    }
    return 4;
}
