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

#include "spells/classes/shaman/totems/TremorTotem.h"
#include "entities/unit/Unit.h"
#include "spells/hooks/EffectValueHook.h"
#include "spells/hooks/Register.h"

#include <cstdint>

namespace
{
    /// Tremor Totem Effect: the pulse of Tremor Totem Passive (8145), three dispel-mechanic effects at the party and raid
    /// within 30 yards: Charm (0), Fear (1), Sleep (2).
    uint32 const TREMOR_TOTEM_EFFECT = 8146;
    /// "Every holder": a count no unit holds that many holders of one mechanic to reach (the engine's dispel stops when
    /// the target holds none).
    int32 const EVERY_HOLDER = INT32_MAX;

    /// 8146 effects 0 to 2: each dispel takes every holder with its mechanic (Shaman::TremorDispelCount).
    SpellHandlerOutcome<void> TremorPulseValue(EffectValueContext& ctx)
    {
        ctx.value = Shaman::TremorDispelCount(ctx.effIndex, ctx.value);
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Shaman::RegisterTremorTotem(SpellHandlerRegistry& registry)
{
    return RegisterScript<EffectValueHook>(registry, TREMOR_TOTEM_EFFECT, &TremorPulseValue) ? 1 : 0;
}

int32 Shaman::TremorDispelCount(SpellEffectIndex effIndex, int32 value)
{
    switch (effIndex)
    {
        case EFFECT_INDEX_0:
        case EFFECT_INDEX_1:
        case EFFECT_INDEX_2:
            return EVERY_HOLDER;
        default:
            return value;
    }
}
