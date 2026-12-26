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


#include "spells/classes/druid/balance/SolarBeam.h"
#include "entities/unit/DynamicObject.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitCasting.h"
#include "spells/hooks/PeriodicTickHook.h"
#include "spells/hooks/Register.h"

namespace
{
    /// Solar Beam: effect 1 is the ground at its target, effect 2 the dummy aura on the druid that ticks each half
    /// second.
    uint32 const SOLAR_BEAM = 78675;
    uint32 const SOLAR_BEAM_SILENCE = 81261;        ///< 1.25 s of silence on each enemy within 5 yards of a place

    /// 78675 effect 2: the druid casts the silence at the place of his beam; with no beam standing nothing is cast.
    SpellHandlerOutcome<void> SolarBeamTick(PeriodicTickContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_2 || !ctx.caster)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        if (DynamicObject* area = ctx.caster->Casting().GetDynObject(SOLAR_BEAM, EFFECT_INDEX_1))
        {
            ctx.CastTriggeredAt(area->Where().X(), area->Where().Y(), area->Where().Z(), SOLAR_BEAM_SILENCE);
        }
        return SpellHandlerOutcome<void>::Return();
    }
}

uint32 Druid::RegisterSolarBeam(SpellHandlerRegistry& registry)
{
    return RegisterScript<PeriodicTickHook>(registry, SOLAR_BEAM, &SolarBeamTick) ? 1 : 0;
}
