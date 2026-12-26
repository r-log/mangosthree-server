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

/**
 * @file EclipsePower.cpp
 * @brief An Eclipse ends when the bar is back at 0.
 */

#include "spells/classes/druid/balance/EclipsePower.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "spells/hooks/PowerAmountHook.h"
#include "spells/hooks/Register.h"

namespace
{
    typedef SpellHandlerOutcome<void> Outcome;

    uint32 const ECLIPSE_MASTERY_DRIVER = 79577;
    uint32 const ECLIPSE_SOLAR = 48517;
    uint32 const ECLIPSE_LUNAR = 48518;

    /// Eclipse Mastery Driver: the Eclipse the bar has left ends. The driver's trigger is the engine's.
    Outcome EclipseEnds(PowerAmountContext& ctx)
    {
        if (Druid::EndsSolarEclipse(ctx.now))
        {
            ctx.unit.Auras().RemoveAurasDueToSpell(ECLIPSE_SOLAR);
        }
        if (Druid::EndsLunarEclipse(ctx.now))
        {
            ctx.unit.Auras().RemoveAurasDueToSpell(ECLIPSE_LUNAR);
        }
        return Outcome::Continue();
    }
}

uint32 Druid::RegisterEclipsePower(SpellHandlerRegistry& registry)
{
    RegisterScript<PowerAmountHook>(registry, ECLIPSE_MASTERY_DRIVER, &EclipseEnds);
    return 1;
}
