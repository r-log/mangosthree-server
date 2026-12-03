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

#include "spells/classes/shaman/totems/EarthbindTotem.h"
#include "entities/Unit.h"

#include <cstdint>

namespace
{
    /// Earthen Power: the dispel of snares (mechanic 11) at the caster's allies within 10 yards.
    uint32 const EARTHEN_POWER = 59566;
    /// "Every holder": a count no unit holds that many snares to reach (the engine's dispel stops when the target holds
    /// none).
    int32 const EVERY_HOLDER = INT32_MAX;

    /// 59566 effect 0: the dispel takes every snare (Shaman::EarthenPowerDispelCount).
    SpellHandlerOutcome<void> EarthenPowerValue(EffectValueContext& ctx)
    {
        ctx.value = Shaman::EarthenPowerDispelCount(ctx.effIndex, ctx.value);
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Shaman::RegisterEarthbindTotem(SpellHandlerRegistry& registry)
{
    return RegisterScript<EffectValueHook>(registry, EARTHEN_POWER, &EarthenPowerValue) ? 1 : 0;
}

int32 Shaman::EarthenPowerDispelCount(SpellEffectIndex effIndex, int32 value)
{
    return effIndex == EFFECT_INDEX_0 ? EVERY_HOLDER : value;
}
