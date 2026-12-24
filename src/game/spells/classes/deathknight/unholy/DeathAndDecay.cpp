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

#include "spells/classes/deathknight/unholy/DeathAndDecay.h"
#include "entities/unit/DynamicObject.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitCasting.h"
#include "spells/hooks/PeriodicTickHook.h"
#include "spells/hooks/Register.h"

namespace
{
    /// 43265 effect 1: the death knight casts the strike at the centre of his Death and Decay area; the tick is the
    /// script's. With no area standing nothing is cast.
    SpellHandlerOutcome<void> DeathAndDecayTick(PeriodicTickContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_1 || !ctx.caster)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        if (DynamicObject* area = ctx.caster->Casting().GetDynObject(DeathKnight::DEATH_AND_DECAY, EFFECT_INDEX_0))
        {
            ctx.CastTriggeredAt(area->Where().X(), area->Where().Y(), area->Where().Z(),
                                DeathKnight::DEATH_AND_DECAY_STRIKE);
        }
        return SpellHandlerOutcome<void>::Return();
    }
}

uint32 DeathKnight::RegisterDeathAndDecay(SpellHandlerRegistry& registry)
{
    uint32 rows = 0;
    rows += RegisterScript<PeriodicTickHook>(registry, DEATH_AND_DECAY, &DeathAndDecayTick) ? 1 : 0;
    return rows;
}
