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
#include "entities/unit/DynamicObject.h"
#include "entities/unit/Unit.h"
#include "data/dbc/DBCStores.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/DamageDoneHook.h"
#include "spells/hooks/LaunchHook.h"
#include "spells/hooks/PeriodicTickHook.h"
#include "spells/hooks/Register.h"
#include "spells/hooks/SelectTargetsHook.h"
#include "entities/unit/UnitAuras.h"
#include "entities/unit/UnitCasting.h"

#include <list>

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
        if (DynamicObject* area = ctx.caster->Casting().GetDynObject(HEALING_RAIN, EFFECT_INDEX_0))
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
        ctx.caster.Auras().RemoveAurasByCasterSpell(FOCUSED_INSIGHT_RAIN, ctx.caster.GetObjectGuid());
        int32 const percent = Shaman::FocusedInsightRainPercent(ctx.caster);
        if (percent > 0)
        {
            int32 const points[MAX_EFFECT_INDEX] = { percent, 0, 0 };
            ctx.CastTriggered(ctx.caster, FOCUSED_INSIGHT_RAIN, points);
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// The most allies Healing Rain heals in full: 73920's effect 0 holds it (the text's "beyond 6"), read as the data
    /// has it; 0 when the spell is not in the data, which splits nothing.
    int32 HealingRainCap()
    {
        SpellEntry const* rain = sSpellStore.LookupEntry(HEALING_RAIN);
        return rain ? rain->CalculateSimpleValue(EFFECT_INDEX_0) : 0;
    }

    /// 73921 effect 0's targets: the units the engine will heal are counted and the count goes to the shaman's own
    /// 73920 holder, effect 1's script word, for the done row of each heal this cast makes. The hook runs before
    /// Spell::FillTargetMap drops the units Spell::CheckTarget refuses, so the count applies the same line-of-sight test
    /// CheckTarget applies to this spell (SpellCheckTarget.cpp: unless the spell ignores line of sight, a target other
    /// than the caster must be seen from the point of the rain, Spells::KeepsGivenPoint). The dead, a
    /// null entry and the shaman's totems are not counted (a totem is no ally of the rule: Chain Heal's jump skips it
    /// too); pets and the shaman himself are. The engine still heals a totem that stands in the area, unchanged. The
    /// list is the engine's. A shaman with no 73920 holder of his own (a heal cast alone) writes nothing.
    SpellHandlerOutcome<void> HealingRainTargets(SelectTargetsContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_0)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        bool const ignoresSight = ctx.spell.HasAttribute(SPELL_ATTR_EX2_IGNORE_LOS);
        // where the heal was cast; with no area standing (a heal cast alone) no point is known and he looks himself
        DynamicObject* area = ctx.caster.Casting().GetDynObject(HEALING_RAIN, EFFECT_INDEX_0);
        int32 allies = 0;
        for (std::list<Unit*>::const_iterator i = ctx.targets.begin(); i != ctx.targets.end(); ++i)
        {
            Unit* unit = *i;
            if (!unit || !unit->IsAlive() || unit->IsTotem())
            {
                continue;
            }
            if (unit != &ctx.caster && !ignoresSight &&
                !(area ? HasLineOfSight(*unit, Geometry::Vector3(area->Where().X(), area->Where().Y(), area->Where().Z()))
                       : HasLineOfSight(*unit, ctx.caster)))
            {
                continue;
            }
            ++allies;
        }
        if (SpellAuraHolder* holder = ctx.caster.Auras().GetSpellAuraHolder(HEALING_RAIN, ctx.caster.GetObjectGuid()))
        {
            AuraHandle(*holder).ScriptWord(EFFECT_INDEX_1) = allies;
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// 73921, each heal: the done multiplier takes the share the count in the 73920 holder's effect 1 word leaves each
    /// ally (HealingRainShare); with the holder gone or no count written the count is 1. The multiplier is part of the
    /// done amount, so the target's taken effects and the crit follow the split.
    SpellHandlerOutcome<void> HealingRainDone(DamageDoneContext& ctx)
    {
        ctx.doneTotalMod *= Shaman::HealingRainHolderShare(ctx.caster, HealingRainCap());
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Shaman::RegisterHealingRain(SpellHandlerRegistry& registry)
{
    uint32 rows = RegisterScript<PeriodicTickHook>(registry, HEALING_RAIN, &HealingRainTick) ? 1 : 0;
    rows += RegisterScript<LaunchHook>(registry, HEALING_RAIN, &HealingRainLaunch) ? 1 : 0;
    rows += RegisterScript<SelectTargetsHook>(registry, HEALING_RAIN_HEAL, &HealingRainTargets) ? 1 : 0;
    rows += RegisterScript<DamageDoneHook>(registry, HEALING_RAIN_HEAL, &HealingRainDone) ? 1 : 0;
    return rows;
}

float Shaman::HealingRainHolderShare(Unit& caster, int32 cap)
{
    int32 allies = 1;
    if (SpellAuraHolder* holder = caster.Auras().GetSpellAuraHolder(HEALING_RAIN, caster.GetObjectGuid()))
    {
        int32 const written = AuraHandle(*holder).ScriptWord(EFFECT_INDEX_1);
        if (written > 0)
        {
            allies = written;
        }
    }
    return HealingRainShare(uint32(allies), cap);
}

float Shaman::HealingRainShare(uint32 allies, int32 cap)
{
    if (cap <= 0 || allies <= uint32(cap))
    {
        return 1.0f;
    }
    return float(cap) / float(allies);
}
