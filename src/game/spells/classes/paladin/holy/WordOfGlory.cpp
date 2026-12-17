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

#include "spells/classes/paladin/holy/WordOfGlory.h"
#include "entities/Unit.h"

namespace
{
    /// Word of Glory: effect 0 the direct heal, effect 1 the heal over time that Glyph of the Long Word brings.
    uint32 const WORD_OF_GLORY = 85673;
    /// Glyph of the Long Word: the heal over time exists only while the paladin holds it.
    uint32 const GLYPH_OF_THE_LONG_WORD = 93466;

    /// 85673, each effect's value: the direct heal (effect 0) is the value and the attack power share of one charge,
    /// times the charges the cast spent; the heal over time (effect 1) is its value times the charges. The glyph's -50%
    /// on the direct heal is its spell modifier, taken from the amount the engine reckons from this value.
    SpellHandlerOutcome<void> WordOfGloryValue(EffectValueContext& ctx)
    {
        if (ctx.effIndex == EFFECT_INDEX_0)
        {
            ctx.value = Paladin::WordOfGloryHeal(ctx.value, ctx.caster.GetTotalAttackPowerValue(BASE_ATTACK),
                                                 ctx.UsedHolyPower());
        }
        else if (ctx.effIndex == EFFECT_INDEX_1)
        {
            ctx.value = Paladin::WordOfGloryOverTime(ctx.value, ctx.UsedHolyPower());
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// 85673, before each unit's hit: a paladin without Glyph of the Long Word has the heal over time (effect 1) taken
    /// off the hit, so that the cast heals up front alone.
    SpellHandlerOutcome<void> WordOfGloryHit(PreHitContext& ctx)
    {
        if (!ctx.caster.HasAura(GLYPH_OF_THE_LONG_WORD))
        {
            ctx.SkipEffect(EFFECT_INDEX_1);
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Paladin::RegisterWordOfGlory(SpellHandlerRegistry& registry)
{
    uint32 rows = RegisterScript<EffectValueHook>(registry, WORD_OF_GLORY, &WordOfGloryValue) ? 1 : 0;
    rows += RegisterScript<PreHitHook>(registry, WORD_OF_GLORY, &WordOfGloryHit) ? 1 : 0;
    return rows;
}

uint32 Paladin::WordOfGloryCharges(uint32 usedHolyPower)
{
    return usedHolyPower > 0 ? usedHolyPower : 1;
}

int32 Paladin::WordOfGloryHeal(int32 value, float attackPower, uint32 usedHolyPower)
{
    float const oneCharge = float(value) + WORD_OF_GLORY_ATTACK_POWER_SHARE * attackPower;
    return int32(oneCharge * float(WordOfGloryCharges(usedHolyPower)));
}

int32 Paladin::WordOfGloryOverTime(int32 value, uint32 usedHolyPower)
{
    return value * int32(WordOfGloryCharges(usedHolyPower));
}
