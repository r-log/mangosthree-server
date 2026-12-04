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

#include "spells/classes/shaman/restoration/HealingRain.h"
#include "spells/classes/shaman/restoration/FocusedInsight.h"
#include "entities/DynamicObject.h"
#include "entities/Unit.h"

namespace
{
    /// Healing Rain: effect 0 is the ground area, effect 1 the dummy aura that ticks every 2 s.
    uint32 const HEALING_RAIN = 73920;
    /// Healing Rain's heal, cast at the point of the area every tick.
    uint32 const HEALING_RAIN_HEAL = 73921;
    /// Focused Insight's carrier for Healing Rain: a ten second modifier on Healing Rain's heal alone, whose one effect
    /// holds the healing percent.
    uint32 const FOCUSED_INSIGHT_RAIN = 96300;

    /// 73920 effect 1: the shaman casts the heal at the point of his Healing Rain area, with no triggering aura; the tick
    /// is the script's. With no area standing nothing is cast.
    SpellHandlerOutcome<void> HealingRainTick(PeriodicTickContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_1 || !ctx.caster)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        if (DynamicObject* area = ctx.caster->GetDynObject(HEALING_RAIN, EFFECT_INDEX_0))
        {
            ctx.CastTriggeredAt(area->Where().X(), area->Where().Y(), area->Where().Z(), HEALING_RAIN_HEAL);
        }
        return SpellHandlerOutcome<void>::Return();
    }

    /// 73920, as the cast goes off (before the cast-end proc spends Focused Insight's charge): the shaman's carrier from
    /// an earlier Healing Rain is taken off first, so that it never outlives its own rain; then, when he holds Focused
    /// Insight's buff, the carrier is put on with the buff's healing percent, and every tick's heal takes it.
    SpellHandlerOutcome<void> HealingRainLaunch(LaunchContext& ctx)
    {
        ctx.caster.RemoveAurasByCasterSpell(FOCUSED_INSIGHT_RAIN, ctx.caster.GetObjectGuid());
        int32 const percent = Shaman::FocusedInsightRainPercent(ctx.caster);
        if (percent > 0)
        {
            int32 const points[MAX_EFFECT_INDEX] = { percent, 0, 0 };
            ctx.CastTriggered(ctx.caster, FOCUSED_INSIGHT_RAIN, points);
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Shaman::RegisterHealingRain(SpellHandlerRegistry& registry)
{
    uint32 rows = RegisterScript<PeriodicTickHook>(registry, HEALING_RAIN, &HealingRainTick) ? 1 : 0;
    rows += RegisterScript<LaunchHook>(registry, HEALING_RAIN, &HealingRainLaunch) ? 1 : 0;
    return rows;
}
