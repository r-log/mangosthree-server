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

#include "spells/classes/shaman/elemental/FireNova.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "spells/hooks/DummyEffectHook.h"
#include "spells/hooks/Register.h"
#include "spells/hooks/SelectTargetsHook.h"

namespace
{
    /// Fire Nova: effect 0 is the dummy effect aimed at the enemies around the caster.
    uint32 const FIRE_NOVA = 1535;
    /// Fire Nova's wave: effect 1 is its damage, at the enemies around its target.
    uint32 const FIRE_NOVA_WAVE = 8349;
    /// Flame Shock: the aura an enemy must hold, cast by the shaman, to emit a wave.
    uint32 const FLAME_SHOCK = 8050;

    /// 1535 effect 0: only the enemies holding the shaman's Flame Shock stay in the list.
    SpellHandlerOutcome<void> FireNovaTargets(SelectTargetsContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_0)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        Shaman::KeepFlameShocked(ctx.targets, ctx.caster.GetObjectGuid());
        return SpellHandlerOutcome<void>::Continue();
    }

    /// 1535 effect 0: the shaman casts the wave at the enemy, triggered, and the effect is the script's.
    SpellHandlerOutcome<void> FireNovaDummy(DummyEffectContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_0 || !ctx.target)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        ctx.CastTriggered(*ctx.target, FIRE_NOVA_WAVE);
        return SpellHandlerOutcome<void>::Return();
    }

    /// 8349 effect 1: the enemy the wave comes from is not hit by it.
    SpellHandlerOutcome<void> FireNovaWaveTargets(SelectTargetsContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_1)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        Shaman::DropEmitter(ctx.targets, ctx.castTarget);
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Shaman::RegisterFireNova(SpellHandlerRegistry& registry)
{
    uint32 rows = 0;
    rows += RegisterScript<SelectTargetsHook>(registry, FIRE_NOVA, &FireNovaTargets) ? 1 : 0;
    rows += RegisterScript<DummyEffectHook>(registry, FIRE_NOVA, &FireNovaDummy) ? 1 : 0;
    rows += RegisterScript<SelectTargetsHook>(registry, FIRE_NOVA_WAVE, &FireNovaWaveTargets) ? 1 : 0;
    return rows;
}

void Shaman::KeepFlameShocked(std::list<Unit*>& targets, ObjectGuid const& shaman)
{
    targets.remove_if([&shaman](Unit const* unit) { return !unit || !unit->Auras().GetSpellAuraHolder(FLAME_SHOCK, shaman); });
}

void Shaman::DropEmitter(std::list<Unit*>& targets, Unit const* emitter)
{
    if (!emitter)
    {
        return;
    }
    targets.remove_if([emitter](Unit const* unit) { return unit == emitter; });
}
