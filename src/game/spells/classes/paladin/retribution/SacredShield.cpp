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

#include "spells/classes/paladin/retribution/SacredShield.h"
#include "entities/unit/Unit.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/Register.h"

namespace
{
    /// Sacred Shield: the talent whose proc casts the absorb 96263.
    uint32 const SACRED_SHIELD = 85285;

    /// 85285: the proc is refused unless the hit takes health off the paladin and leaves him below 30 percent of his
    /// maximum health. A hit that takes none (an absorb took it whole: the text reads "reduced") gives no shield. The
    /// hit's procs come before its damage is taken off his health, so the test is his health less the damage of the
    /// event (Unit::HealthBelowPctDamaged). A hit that passes goes on to the engine's own proc handling, which casts
    /// the absorb and starts the proc cooldown.
    SpellHandlerOutcome<bool> SacredShieldCheckProc(CheckProcContext& ctx)
    {
        if (ctx.damage == 0 ||
            !ctx.owner.HealthBelowPctDamaged(Paladin::SACRED_SHIELD_HEALTH_PERCENT, ctx.damage))
        {
            return SpellHandlerOutcome<bool>::Return(false);
        }
        return SpellHandlerOutcome<bool>::Continue();
    }
}

uint32 Paladin::RegisterSacredShield(SpellHandlerRegistry& registry)
{
    return RegisterScript<CheckProcHook>(registry, SACRED_SHIELD, &SacredShieldCheckProc) ? 1 : 0;
}
