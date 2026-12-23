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

#include "spells/classes/shaman/elemental/Earthquake.h"
#include "entities/unit/DynamicObject.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitCasting.h"
#include "spells/hooks/DummyEffectHook.h"
#include "spells/hooks/PeriodicTickHook.h"
#include "spells/hooks/Register.h"
#include "Utilities/Util.h"

namespace
{
    /// Earthquake: effect 0 is the ground area (a persistent area aura), effect 1 the dummy aura that ticks every second.
    uint32 const EARTHQUAKE = 61882;
    /// Earthquake's shake: effect 0 damages the enemies at the point, effect 1 (value 10) is the knock-down's chance.
    uint32 const EARTHQUAKE_SHAKE = 77478;
    /// The stun a knock-down puts on an enemy: 2 s.
    uint32 const EARTHQUAKE_KNOCKDOWN = 77505;

    /// 61882 effect 1: the shaman casts the shake at the point of his Earthquake area; the tick is the script's. With no
    /// area standing nothing is cast.
    SpellHandlerOutcome<void> EarthquakeTick(PeriodicTickContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_1 || !ctx.caster)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        if (DynamicObject* area = ctx.caster->Casting().GetDynObject(EARTHQUAKE, EFFECT_INDEX_0))
        {
            ctx.CastTriggeredAt(area->Where().X(), area->Where().Y(), area->Where().Z(), EARTHQUAKE_SHAKE);
        }
        return SpellHandlerOutcome<void>::Return();
    }

    /// 77478 effect 1: each enemy the shake hits is knocked down when the roll is below the effect's value.
    SpellHandlerOutcome<void> EarthquakeKnockdown(DummyEffectContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_1 || !ctx.target)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        if (Shaman::EarthquakeKnocks(ctx.value, irand(0, 99)))
        {
            ctx.CastTriggered(*ctx.target, EARTHQUAKE_KNOCKDOWN);
        }
        return SpellHandlerOutcome<void>::Return();
    }
}

uint32 Shaman::RegisterEarthquake(SpellHandlerRegistry& registry)
{
    uint32 rows = 0;
    rows += RegisterScript<PeriodicTickHook>(registry, EARTHQUAKE, &EarthquakeTick) ? 1 : 0;
    rows += RegisterScript<DummyEffectHook>(registry, EARTHQUAKE_SHAKE, &EarthquakeKnockdown) ? 1 : 0;
    return rows;
}

bool Shaman::EarthquakeKnocks(int32 chance, int32 roll)
{
    return chance > roll;
}
