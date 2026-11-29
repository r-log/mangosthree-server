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

#include "spells/classes/warlock/affliction/LifeTap.h"
#include "entities/Unit.h"

#include <cstdint>

namespace
{
    /// Life Tap: its first effect is the dummy effect that does the tap.
    uint32 const LIFE_TAP[] = { 1454 };

    /// The energize spell that gives the mana: its one effect is an energize at the caster, whose value the tap sets.
    uint32 const LIFE_TAP_ENERGIZE = 31818;

    /// The effects of Life Tap that hold its numbers in the client's data: the share of the maximum health it costs
    /// (15) and the share of that cost it gives as mana (120).
    SpellEffectIndex const COST_EFFECT = EFFECT_INDEX_2;
    SpellEffectIndex const MANA_EFFECT = EFFECT_INDEX_1;

    /// 1454: Life Tap's dummy effect. The caster pays his cost in health, taken with no log line, and casts the energize
    /// spell at himself, triggered, with the mana it gives as its value (Warlock::LifeTapPay). Nothing is paid, and no
    /// mana given, when his health does not reach the cost, and when the cost is too small to give any mana. Return():
    /// the effect is done.
    SpellHandlerOutcome<void> LifeTapped(DummyEffectContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_0)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        int32 const mana = Warlock::LifeTapPay(ctx.caster, ctx.spell.CalculateSimpleValue(COST_EFFECT),
                                               ctx.spell.CalculateSimpleValue(MANA_EFFECT));
        if (mana > 0)
        {
            int32 const basePoints[MAX_EFFECT_INDEX] = { mana, 0, 0 };
            ctx.CastTriggered(ctx.caster, LIFE_TAP_ENERGIZE, basePoints);
        }
        return SpellHandlerOutcome<void>::Return();
    }
}

uint32 Warlock::RegisterLifeTap(SpellHandlerRegistry& registry)
{
    return RegisterRanks<DummyEffectHook>(registry, LIFE_TAP, &LifeTapped);
}

uint32 Warlock::LifeTapCost(uint32 maxHealth, int32 percent)
{
    return percent > 0 ? uint32(uint64(maxHealth) * uint32(percent) / 100) : 0;
}

int32 Warlock::LifeTapMana(uint32 cost, int32 percent)
{
    if (percent <= 0)
    {
        return 0;
    }
    uint64 const mana = uint64(cost) * uint32(percent) / 100;
    return mana > uint64(INT32_MAX) ? INT32_MAX : int32(mana);
}

bool Warlock::LifeTapPays(uint32 health, uint32 cost)
{
    return health > cost;
}

int32 Warlock::LifeTapPay(Unit& warlock, int32 costPercent, int32 manaPercent)
{
    uint32 const cost = LifeTapCost(warlock.GetMaxHealth(), costPercent);
    int32 const mana = LifeTapMana(cost, manaPercent);
    if (mana <= 0 || !LifeTapPays(warlock.GetHealth(), cost))
    {
        return 0;
    }
    warlock.ModifyHealth(-int32(cost));
    return mana;
}
