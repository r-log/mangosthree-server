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

#include "spells/classes/warlock/destruction/Conflagrate.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/EffectValueHook.h"
#include "spells/hooks/Register.h"

#include <cstdint>

namespace
{
    /// Conflagrate.
    uint32 const CONFLAGRATE[] = { 17962 };

    /// Immolate: the warlock's own holder on the target is the one Conflagrate reads.
    uint32 const IMMOLATE = 348;

    /// The effect of Immolate that holds the damage over time.
    SpellEffectIndex const IMMOLATE_TICK_EFFECT = EFFECT_INDEX_2;

    /// The effect of Conflagrate that holds the percent of the Immolate it deals (its base points, 60).
    SpellEffectIndex const PERCENT_EFFECT = EFFECT_INDEX_1;

    /// 17962: Conflagrate's first effect. The hit replaces the effect's placeholder value with the warlock's own
    /// Immolate on the target as it ticks, over the ticks of a whole Immolate, at the percent of the second effect
    /// (Warlock::ConflagrateDamage). The value stays when the warlock holds no Immolate on the target: the cast check
    /// has refused the cast then.
    SpellHandlerOutcome<void> ConflagrateEffect(EffectValueContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_0 || !ctx.target)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        SpellAuraHolder* holder = ctx.target->Auras().GetSpellAuraHolder(IMMOLATE, ctx.caster.GetObjectGuid());
        if (!holder)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        AuraHandle const immolate(*holder);
        uint32 const ticks = Warlock::WholeTicks(immolate.MaxDuration(), immolate.Period(IMMOLATE_TICK_EFFECT));
        ctx.value = Warlock::ConflagrateDamage(immolate.Amount(IMMOLATE_TICK_EFFECT), ticks,
                                               ctx.spell.CalculateSimpleValue(PERCENT_EFFECT));
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Warlock::RegisterConflagrate(SpellHandlerRegistry& registry)
{
    return RegisterRanks<EffectValueHook>(registry, CONFLAGRATE, &ConflagrateEffect);
}

uint32 Warlock::WholeTicks(int32 maxDuration, int32 period)
{
    return maxDuration > 0 && period > 0 ? uint32(maxDuration / period) : 0;
}

int32 Warlock::ConflagrateDamage(int32 tick, uint32 ticks, int32 percent)
{
    if (tick <= 0 || ticks == 0 || percent <= 0)
    {
        return 0;
    }
    int64 const damage = int64(tick) * int64(ticks) * int64(percent) / 100;
    return damage > INT32_MAX ? INT32_MAX : int32(damage);
}
