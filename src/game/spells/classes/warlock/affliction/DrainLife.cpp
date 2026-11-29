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

#include "spells/classes/warlock/affliction/DrainLife.h"
#include "entities/Unit.h"

namespace
{
    /// Drain Life, and Drain Life under Soulburn: two channels with the same first effect, a periodic damage.
    uint32 const DRAIN_LIFE[] = { 689, 89420 };

    /// The heal each tick gives: a heal of 2% of the target's maximum health, aimed at the warlock ("Health Energize"
    /// in the client's data).
    uint32 const DRAIN_LIFE_HEAL = 89653;

    /// 689, 89420: Drain Life's tick. For a tick of the damage effect that deals damage, the warlock casts the heal at
    /// himself, triggered by the channel's spell (Warlock::DrainLifeHeals); the tick itself is the engine's.
    SpellHandlerOutcome<void> DrainLifeTicked(PeriodicTickContext& ctx)
    {
        if (Warlock::DrainLifeHeals(ctx.effIndex, ctx.dummy, ctx.amount, ctx.caster != NULL))
        {
            ctx.caster->CastSpell(ctx.caster, DRAIN_LIFE_HEAL, true, NULL, NULL, ObjectGuid(), &ctx.spell);
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Warlock::RegisterDrainLife(SpellHandlerRegistry& registry)
{
    return RegisterRanks<PeriodicTickHook>(registry, DRAIN_LIFE, &DrainLifeTicked);
}

bool Warlock::DrainLifeHeals(SpellEffectIndex effect, bool dummyTick, uint32 amount, bool casterFound)
{
    return effect == EFFECT_INDEX_0 && !dummyTick && amount > 0 && casterFound;
}
