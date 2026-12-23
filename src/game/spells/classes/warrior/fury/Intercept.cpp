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

#include "spells/classes/warrior/fury/Intercept.h"
#include "spells/classes/warrior/arms/Juggernaut.h"
#include "entities/unit/Unit.h"
#include "spells/hooks/AfterCastHook.h"
#include "spells/hooks/Register.h"
#include "entities/unit/UnitAuras.h"

namespace
{
    /// 20252, after its cast: a caster who holds Juggernaut (64976) casts 96215 at himself, triggered, so that Charge
    /// waits for the cooldown Intercept started; a caster without the talent casts nothing.
    SpellHandlerOutcome<void> InterceptAfterCast(AfterCastContext& ctx)
    {
        if (ctx.caster.Auras().HasAura(Warrior::JUGGERNAUT))
        {
            ctx.CastTriggered(ctx.caster, Warrior::INTERCEPT_CHARGE_COOLDOWN);
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Warrior::RegisterIntercept(SpellHandlerRegistry& registry)
{
    return RegisterScript<AfterCastHook>(registry, INTERCEPT, &InterceptAfterCast) ? 1 : 0;
}
