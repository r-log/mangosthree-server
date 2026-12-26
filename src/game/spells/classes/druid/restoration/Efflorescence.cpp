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

#include "spells/classes/druid/restoration/Efflorescence.h"
#include "data/dbc/DBCStructure.h"
#include "data/dbc/SharedDefines.h"
#include "entities/unit/DynamicObject.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitCasting.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/PeriodicTickHook.h"
#include "spells/hooks/Register.h"
#include "spells/hooks/SelectTargetsHook.h"

#include <cstring>
#include <list>

namespace
{
    uint32 const EFFLORESCENCE_RANKS[] = { 34151, 81274, 81275 };
    /// The circle: effect 0 is the ground area, effect 1 the dummy aura that ticks each second and holds the pulse.
    uint32 const EFFLORESCENCE_CIRCLE = 81262;
    /// The circle's heal.
    uint32 const EFFLORESCENCE_HEAL = 81269;
    uint32 const PULSE_TARGETS = 3;

    /// The talent's proc: its class mask names Healing Touch, and the talent works from Swiftmend alone.
    SpellHandlerOutcome<bool> EfflorescenceProc(CheckProcContext& /*ctx*/)
    {
        return SpellHandlerOutcome<bool>::Return(false);
    }

    /// The circle's tick: the heal at the area's point. The point is kept in the holder's three words, since the last
    /// tick comes as the area runs out and can find it gone.
    SpellHandlerOutcome<void> EfflorescenceTick(PeriodicTickContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_1 || !ctx.caster)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        float point[MAX_EFFECT_INDEX] = { 0.0f, 0.0f, 0.0f };
        static_assert(sizeof(float) == sizeof(int32), "a script word holds a coordinate");
        if (DynamicObject* area = ctx.caster->Casting().GetDynObject(EFFLORESCENCE_CIRCLE, EFFECT_INDEX_0))
        {
            point[0] = area->Where().X();
            point[1] = area->Where().Y();
            point[2] = area->Where().Z();
            for (uint32 i = 0; i < MAX_EFFECT_INDEX; ++i)
            {
                memcpy(&ctx.aura.ScriptWord(SpellEffectIndex(i)), &point[i], sizeof(float));
            }
        }
        else
        {
            for (uint32 i = 0; i < MAX_EFFECT_INDEX; ++i)
            {
                memcpy(&point[i], &ctx.aura.ScriptWord(SpellEffectIndex(i)), sizeof(float));
            }
        }
        if (point[0] != 0.0f || point[1] != 0.0f)
        {
            int32 const points[MAX_EFFECT_INDEX] = { ctx.aura.Amount(EFFECT_INDEX_1), 0, 0 };
            ctx.CastTriggeredAt(point[0], point[1], point[2], EFFLORESCENCE_HEAL, points);
        }
        return SpellHandlerOutcome<void>::Return();
    }

    /// The circle heals the three most hurt in it, the druid himself among them when he is one. Those he cannot see go
    /// first: the engine drops them after this row, and they would take a heal from the next most hurt.
    SpellHandlerOutcome<void> EfflorescenceTargets(SelectTargetsContext& ctx)
    {
        if (!ctx.spell.HasAttribute(SPELL_ATTR_EX2_IGNORE_LOS))
        {
            Unit const& caster = ctx.caster;
            ctx.targets.remove_if([&caster](Unit const* unit)
            {
                return unit && unit != &caster && !HasLineOfSight(*unit, caster);
            });
        }
        Druid::KeepMostHurt(ctx.targets, PULSE_TARGETS);
        return SpellHandlerOutcome<void>::Return();
    }
}

uint32 Druid::RegisterEfflorescence(SpellHandlerRegistry& registry)
{
    uint32 rows = RegisterRanks<CheckProcHook>(registry, EFFLORESCENCE_RANKS, &EfflorescenceProc);
    rows += RegisterScript<PeriodicTickHook>(registry, EFFLORESCENCE_CIRCLE, &EfflorescenceTick) ? 1 : 0;
    rows += RegisterScript<SelectTargetsHook>(registry, EFFLORESCENCE_HEAL, &EfflorescenceTargets) ? 1 : 0;
    return rows;
}

int32 Druid::EfflorescencePulse(uint32 swiftmend, int32 percent)
{
    return int32(int64(swiftmend) * percent / 100);
}

void Druid::KeepMostHurt(std::list<Unit*>& units, uint32 count)
{
    units.remove_if([](Unit const* unit) { return !unit || !unit->IsAlive(); });
    units.sort([](Unit const* a, Unit const* b) { return a->GetHealthPercent() < b->GetHealthPercent(); });
    if (units.size() > count)
    {
        units.resize(count);
    }
}
