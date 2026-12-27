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

#include "spells/classes/hunter/Hunter.h"
#include "spells/classes/hunter/survival/TrapLauncher.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "entities/unit/UnitCasting.h"
#include "spells/hooks/AuraRemoveHook.h"
#include "spells/hooks/LaunchHook.h"
#include "spells/hooks/Register.h"

namespace
{
    uint32 const TRAP_LAUNCHER = 77769;
    /// The hidden aura that swaps the two traps Trap Launcher's three effects cannot name.
    uint32 const TRAP_LAUNCHER_SECOND = 82946;
    uint32 const IMMOLATION_TRAP_LAUNCHED = 82945;
    uint32 const SNAKE_TRAP_LAUNCHED = 82948;

    /// 77769: casts the second half and turns Auto Shot off.
    SpellHandlerOutcome<void> TrapLauncherLaunch(LaunchContext& ctx)
    {
        ctx.CastTriggered(ctx.caster, TRAP_LAUNCHER_SECOND);
        ctx.caster.Casting().InterruptSpell(CURRENT_AUTOREPEAT_SPELL);
        return SpellHandlerOutcome<void>::Continue();
    }

    /// 77769: the second half goes with it.
    SpellHandlerOutcome<void> TrapLauncherRemoved(AuraRemoveContext& ctx)
    {
        if (Hunter::TrapLauncherEnds(ctx.mode))
        {
            ctx.RemoveAura(ctx.target, TRAP_LAUNCHER_SECOND);
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// 82945, 82948: the launch uses Trap Launcher up. Its own effects name neither spell, so the override consumption
    /// of the cast does not.
    SpellHandlerOutcome<void> SecondHalfTrapLaunch(LaunchContext& ctx)
    {
        ctx.caster.Auras().RemoveAurasDueToSpell(TRAP_LAUNCHER);
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Hunter::RegisterTrapLauncher(SpellHandlerRegistry& registry)
{
    uint32 rows = 0;
    rows += RegisterScript<LaunchHook>(registry, TRAP_LAUNCHER, &TrapLauncherLaunch) ? 1 : 0;
    rows += RegisterScript<AuraRemoveHook>(registry, TRAP_LAUNCHER, &TrapLauncherRemoved) ? 1 : 0;
    rows += RegisterScript<LaunchHook>(registry, IMMOLATION_TRAP_LAUNCHED, &SecondHalfTrapLaunch) ? 1 : 0;
    rows += RegisterScript<LaunchHook>(registry, SNAKE_TRAP_LAUNCHED, &SecondHalfTrapLaunch) ? 1 : 0;
    return rows;
}
