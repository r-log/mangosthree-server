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

#include "spells/classes/druid/feral/FeralCharge.h"
#include "entities/unit/Unit.h"
#include "spells/hooks/CheckCastHook.h"
#include "spells/hooks/Register.h"

namespace
{
    uint32 const FERAL_CHARGE_CAT = 49376;

    /// A root refuses the leap, so no energy is spent and no cooldown starts.
    /// The engine's own test is for the charge effect, which the bear's charge has and the cat's leap has not.
    SpellHandlerOutcome<SpellCastResult> LeapCheck(CheckCastContext& ctx)
    {
        if (ctx.caster.Blocked(Motion::ReasonRooted))
        {
            return SpellHandlerOutcome<SpellCastResult>::Return(SPELL_FAILED_ROOTED);
        }
        return SpellHandlerOutcome<SpellCastResult>::Continue();
    }
}

uint32 Druid::RegisterFeralCharge(SpellHandlerRegistry& registry)
{
    return RegisterScript<CheckCastHook>(registry, FERAL_CHARGE_CAT, &LeapCheck) ? 1 : 0;
}
