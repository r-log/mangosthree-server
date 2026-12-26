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
 * @brief The Eclipse mastery driver's row: an Eclipse ends when the bar is back at 0, an end of the bar puts its marker
 * on and pays Euphoria's mana, and an emptied bar forgets both.
 */

#include "spells/classes/druid/balance/EclipsePower.h"
#include "spells/classes/druid/balance/Eclipse.h"
#include "entities/unit/PowerAmount.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/PowerAmountHook.h"
#include "spells/hooks/Register.h"

namespace
{
    typedef SpellHandlerOutcome<void> Outcome;

    uint32 const EUPHORIA_MANA = 81070;

    /// Eclipse Mastery Driver, asked once for each of its two ends. The Eclipse of an end reached is the engine's
    /// cast after this row, so the marker and the mana come first (the retail 4.3.4 order).
    Outcome EclipseBarMoved(PowerAmountContext& ctx)
    {
        Unit& druid = ctx.unit;
        if (Druid::EndsSolarEclipse(ctx.now))
        {
            druid.Auras().RemoveAurasDueToSpell(Druid::ECLIPSE_SOLAR);
        }
        if (Druid::EndsLunarEclipse(ctx.now))
        {
            druid.Auras().RemoveAurasDueToSpell(Druid::ECLIPSE_LUNAR);
        }
        if (ctx.emptied)
        {
            druid.Auras().RemoveAurasDueToSpell(Druid::LUNAR_REACHED);
            druid.Auras().RemoveAurasDueToSpell(Druid::SOLAR_REACHED);
            if (int32* counter = Druid::WrathCounter(druid))
            {
                *counter = 0;
            }
            return Outcome::Continue();
        }
        if (!ReachesPowerAmount(ctx.before, ctx.now, ctx.amount))
        {
            return Outcome::Continue();
        }

        bool const solar = ctx.amount > 0;
        ctx.CastTriggered(druid, solar ? Druid::SOLAR_REACHED : Druid::LUNAR_REACHED);
        druid.Auras().RemoveAurasDueToSpell(solar ? Druid::LUNAR_REACHED : Druid::SOLAR_REACHED);
        if (uint32 const euphoria = Druid::EuphoriaOf(druid))
        {
            SpellAuraHolder* talent = druid.Auras().GetSpellAuraHolder(euphoria);
            int32 basePoints[MAX_EFFECT_INDEX] = { AuraHandle(*talent).Amount(EFFECT_INDEX_2), 0, 0 };
            ctx.CastTriggered(druid, EUPHORIA_MANA, basePoints);
        }
        return Outcome::Continue();
    }
}

uint32 Druid::RegisterEclipsePower(SpellHandlerRegistry& registry)
{
    RegisterScript<PowerAmountHook>(registry, ECLIPSE_MASTERY_DRIVER, &EclipseBarMoved);
    return 1;
}
