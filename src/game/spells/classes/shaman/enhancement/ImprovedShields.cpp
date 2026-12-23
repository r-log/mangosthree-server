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

#include "spells/classes/shaman/enhancement/ImprovedShields.h"
#include "spells/data/SpellMgr.h"
#include "entities/unit/Unit.h"
#include "spells/hooks/EffectValueHook.h"
#include "spells/hooks/Register.h"
#include "entities/unit/UnitCombat.h"

namespace
{
    /// Water Shield's orb: the energize 52127 triggers on a proc.
    uint32 const WATER_SHIELD_ORB = 52128;

    /// 52128 effect 0: the orb's mana from the exact value, the talent's percent included.
    SpellHandlerOutcome<void> OrbValue(EffectValueContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_0)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        float exact = 0.0f;
        ctx.caster.Combat().CalculateSpellDamage(ctx.target, &ctx.spell, EFFECT_INDEX_0, NULL, &exact);
        ctx.value = Shaman::WaterShieldOrbMana(exact, ctx.value);
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Shaman::RegisterImprovedShields(SpellHandlerRegistry& registry)
{
    return RegisterScript<EffectValueHook>(registry, WATER_SHIELD_ORB, &OrbValue) ? 1 : 0;
}

int32 Shaman::WaterShieldOrbMana(float exactValue, int32 currentValue)
{
    return exactValue >= 1.0f ? int32(exactValue) : currentValue;
}
