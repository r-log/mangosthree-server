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

#include "spells/classes/rogue/subtlety/SmokeBomb.h"
#include "entities/unit/DynamicObject.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitCasting.h"
#include "spells/hooks/PeriodicTickHook.h"
#include "spells/hooks/Register.h"

#include <cstring>

namespace
{
    /// The bomb: effect 0 is the ground area, effect 1 the dummy aura on the rogue that pulses each 500 ms.
    uint32 const SMOKE_BOMB = 76577;
    /// The cloud's pulse: the interfere-targeting aura for everybody inside.
    uint32 const SMOKE_CLOUD = 88611;

    /// The pulse at the ground area's point. The point is kept in the holder's three words, since the last pulse comes
    /// as the area runs out and can find it gone.
    SpellHandlerOutcome<void> SmokeBombTick(PeriodicTickContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_1 || !ctx.caster)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        float point[MAX_EFFECT_INDEX] = { 0.0f, 0.0f, 0.0f };
        static_assert(sizeof(float) == sizeof(int32), "a script word holds a coordinate");
        DynamicObject* area = ctx.caster->Casting().GetDynObject(SMOKE_BOMB, EFFECT_INDEX_0);
        if (area)
        {
            point[0] = area->Where().X();
            point[1] = area->Where().Y();
            point[2] = area->Where().Z();
        }
        for (uint32 i = 0; i < MAX_EFFECT_INDEX; ++i)
        {
            int32& word = ctx.aura.ScriptWord(SpellEffectIndex(i));
            if (area)
            {
                memcpy(&word, &point[i], sizeof(float));
            }
            else
            {
                memcpy(&point[i], &word, sizeof(float));
            }
        }
        if (point[0] != 0.0f || point[1] != 0.0f)
        {
            ctx.CastTriggeredAt(point[0], point[1], point[2], SMOKE_CLOUD);
        }
        return SpellHandlerOutcome<void>::Return();
    }
}

uint32 Rogue::RegisterSmokeBomb(SpellHandlerRegistry& registry)
{
    return RegisterScript<PeriodicTickHook>(registry, SMOKE_BOMB, &SmokeBombTick) ? 1 : 0;
}
