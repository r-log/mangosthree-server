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

#include "spells/classes/paladin/protection/GuardedByTheLight.h"
#include "spells/classes/paladin/holy/WordOfGlory.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "spells/hooks/AfterHitHook.h"
#include "spells/hooks/AuraHandle.h"

#include <cstdint>

uint32 Paladin::RegisterGuardedByTheLight(SpellHandlerRegistry& /*registry*/)
{
    return 0;
}

int32 Paladin::GuardedByTheLightPercent(Unit const& paladin)
{
    for (uint32 rank : GUARDED_BY_THE_LIGHT_RANKS)
    {
        if (SpellAuraHolder* holder = paladin.Auras().GetSpellAuraHolder(rank))
        {
            return AuraHandle(*holder).Amount(EFFECT_INDEX_0);
        }
    }
    return 0;
}

float Paladin::GuardedByTheLightFactor(int32 percent, float summedModifier)
{
    return SelflessHealerFactor(percent, summedModifier);
}

int32 Paladin::GuardedShield(uint32 wasted, int32 left)
{
    int64 const kept = left > 0 ? left : 0;
    int64 const sum = kept + int64(wasted);
    return sum < INT32_MAX ? int32(sum) : INT32_MAX;
}

void Paladin::GuardedShieldFromHeal(AfterHitContext& ctx)
{
    if (&ctx.target != &ctx.caster || ctx.overheal == 0 ||
        !ctx.caster.Auras().HasAura(GUARDED_BY_THE_LIGHT_SHIELD_RANK))
    {
        return;
    }
    SpellAuraHolder* own = ctx.caster.Auras().GetSpellAuraHolder(GUARDED_SHIELD, ctx.caster.GetObjectGuid());
    int32 const left = own ? AuraHandle(*own).Amount(EFFECT_INDEX_0) : 0;
    int32 const basePoints[MAX_EFFECT_INDEX] = { GuardedShield(ctx.overheal, left), 0, 0 };
    ctx.CastTriggered(ctx.caster, GUARDED_SHIELD, basePoints);
}
