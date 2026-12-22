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

    /// 85673 effect 0's value: the direct heal is the value and the attack power share of one charge, and the charges
    /// the cast spent go into the cast's word for the done row and the after-hit row. The glyph's -50% on the direct
    /// heal is its spell modifier, taken from the amount the engine reckons from this value. Effect 1 has no part here:
    /// it is an aura effect, whose aura is built from the effect's base points and ignores the value (the after-hit row
    /// takes the heal over time's charges).
    SpellHandlerOutcome<void> WordOfGloryValue(EffectValueContext& ctx)
    {
        if (ctx.effIndex == EFFECT_INDEX_0)
        {
            ctx.value = Paladin::WordOfGloryHeal(ctx.value, ctx.caster.GetTotalAttackPowerValue(BASE_ATTACK));
            ctx.SetCastWord(int32(Paladin::WordOfGloryCharges(ctx.UsedHolyPower())));
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// 85673, each heal's done step: the done total takes the charges the effect-value row wrote into the cast's word,
    /// so the engine's (value + spell power share) x done becomes the whole amount of one charge times the charges. A
    /// call with no word (the periodic heal's apply, a report of the amount) is one charge.
    SpellHandlerOutcome<void> WordOfGloryDoneRow(DamageDoneContext& ctx)
    {
        ctx.doneTotalMod = Paladin::WordOfGloryDone(ctx.doneTotalMod, ctx.CastWord());
        return SpellHandlerOutcome<void>::Continue();
    }

    /// 85673, after the heal is dealt (the hit's effects and the add of its holder come before it): the heal over time
    /// the hit put on the friend, which only Glyph of the Long Word leaves (the pre-hit row below), stands with the
    /// amount the apply step made, one tick with the spell power share and the done percents. The row multiplies it by
    /// the charges in the cast's word, so each charge counts its tick, its share and the percents once. SetAmount
    /// writes the number alone: ChangeAmount applies the aura again, and the apply would add the share and the percents
    /// a second time. The holder's script word at effect 1 marks one multiplied already (the charges it was), so a
    /// holder an earlier cast left, when this hit put none on, is left as it is; a holder this hit made holds 0 there.
    SpellHandlerOutcome<void> WordOfGloryAfterHit(AfterHitContext& ctx)
    {
        SpellAuraHolder* holder = ctx.target.GetSpellAuraHolder(WORD_OF_GLORY, ctx.caster.GetObjectGuid());
        if (!holder)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        AuraHandle handle(*holder);
        if (handle.HasEffect(EFFECT_INDEX_1) && handle.ScriptWord(EFFECT_INDEX_1) == 0)
        {
            int32 const tick = handle.Amount(EFFECT_INDEX_1);
            handle.SetAmount(EFFECT_INDEX_1, Paladin::WordOfGloryOverTime(tick, ctx.CastWord()));
            handle.ScriptWord(EFFECT_INDEX_1) = int32(Paladin::WordOfGloryChargesOf(ctx.CastWord()));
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

    /// 85673 as it goes off, after the cost is taken and before its heal: the cast uses up the caster's Divine
    /// Purpose, which made it free and counted as 3 Holy Power.
    SpellHandlerOutcome<void> WordOfGloryLaunch(LaunchContext& ctx)
    {
        Paladin::SpendDivinePurpose(ctx);
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Paladin::RegisterWordOfGlory(SpellHandlerRegistry& registry)
{
    uint32 rows = RegisterScript<EffectValueHook>(registry, WORD_OF_GLORY, &WordOfGloryValue) ? 1 : 0;
    rows += RegisterScript<PreHitHook>(registry, WORD_OF_GLORY, &WordOfGloryHit) ? 1 : 0;
    rows += RegisterScript<DamageDoneHook>(registry, WORD_OF_GLORY, &WordOfGloryDoneRow) ? 1 : 0;
    rows += RegisterScript<AfterHitHook>(registry, WORD_OF_GLORY, &WordOfGloryAfterHit) ? 1 : 0;
    rows += RegisterScript<LaunchHook>(registry, WORD_OF_GLORY, &WordOfGloryLaunch) ? 1 : 0;
    return rows;
}

uint32 Paladin::WordOfGloryCharges(uint32 usedHolyPower)
{
    return usedHolyPower > 0 ? usedHolyPower : 1;
}

int32 Paladin::WordOfGloryHeal(int32 value, float attackPower)
{
    return int32(float(value) + WORD_OF_GLORY_ATTACK_POWER_SHARE * attackPower);
}

uint32 Paladin::WordOfGloryChargesOf(int32 castWord)
{
    return WordOfGloryCharges(castWord > 0 ? uint32(castWord) : 0);
}

float Paladin::WordOfGloryDone(float done, int32 castWord)
{
    return done * float(WordOfGloryChargesOf(castWord));
}

int32 Paladin::WordOfGloryOverTime(int32 amount, int32 castWord)
{
    return amount * int32(WordOfGloryChargesOf(castWord));
}
