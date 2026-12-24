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
#include "spells/classes/paladin/protection/EternalGlory.h"
#include "spells/classes/paladin/protection/GuardedByTheLight.h"
#include "spells/SpellModMgr.h"
#include "entities/unit/Unit.h"
#include "spells/hooks/AfterCastHook.h"
#include "spells/hooks/AfterHitHook.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/DamageDoneHook.h"
#include "spells/hooks/EffectValueHook.h"
#include "spells/hooks/LaunchHook.h"
#include "spells/hooks/PreHitHook.h"
#include "spells/hooks/Register.h"
#include "entities/unit/UnitAuras.h"

namespace
{
    /// Word of Glory: effect 0 the direct heal, effect 1 the heal over time that Glyph of the Long Word brings.
    uint32 const WORD_OF_GLORY = 85673;
    /// Glyph of the Long Word: the heal over time exists only while the paladin holds it.
    uint32 const GLYPH_OF_THE_LONG_WORD = 93466;

    /// Selfless Healer, rank 1 (85803) and rank 2 (85804): effect 0 holds the percent more a heal on another is
    /// worth (25, 50) and effect 1 the percent of damage done a charge of Holy Power spent gives (2, 4). The buff it
    /// gives, Selfless (90811), is a damage-done percent aura of all schools lasting 10 s.
    uint32 const SELFLESS_HEALER_RANK_ONE = 85803;
    uint32 const SELFLESS_HEALER_RANK_TWO = 85804;
    uint32 const SELFLESS = 90811;
    uint32 const SELFLESS_HEALER_RANKS[] = { SELFLESS_HEALER_RANK_ONE, SELFLESS_HEALER_RANK_TWO };

    /// The rank of Selfless Healer `paladin` holds, the second before the first; NULL when he holds neither.
    SpellAuraHolder* SelflessHealerRank(Unit const& paladin)
    {
        SpellAuraHolder* rank = paladin.Auras().GetSpellAuraHolder(SELFLESS_HEALER_RANK_TWO);
        return rank ? rank : paladin.Auras().GetSpellAuraHolder(SELFLESS_HEALER_RANK_ONE);
    }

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

    /// The summed spell modifiers the engine takes after the done step for 85673's heal of this kind, as a fraction
    /// (0.1 for Glyph of Word of Glory): SPELLMOD_DOT for a tick, SPELLMOD_DAMAGE for the direct heal.
    float SummedModifier(DamageDoneContext& ctx)
    {
        float modified = 1.0f;
        if (SpellModMgr* mods = ctx.caster.GetSpellMods())
        {
            SpellModOp const op = ctx.damageType == DOT ? SPELLMOD_DOT : SPELLMOD_DAMAGE;
            mods->ApplySpellMod(WORD_OF_GLORY, op, modified);
        }
        return modified - 1.0f;
    }

    /// 85673, each heal's done step: the done total takes the charges the effect-value row wrote into the cast's word,
    /// so the engine's (value + spell power share) x done becomes the whole amount of one charge times the charges. A
    /// call with no word (the periodic heal's apply, a report of the amount) is one charge.
    SpellHandlerOutcome<void> WordOfGloryDoneRow(DamageDoneContext& ctx)
    {
        ctx.doneTotalMod = Paladin::WordOfGloryDone(ctx.doneTotalMod, ctx.CastWord());

        // Selfless Healer: a heal on another (the direct heal and the heal over time alike) is worth the talent's
        // percent more, added to the summed spell modifiers of the heal's own kind (the glyphs: SPELLMOD_DAMAGE for
        // the direct heal, SPELLMOD_DOT for the heal over time), which the engine takes after this step; reading the
        // sum through the manager changes none of them (ApplySpellMod reads its lists and spends no charge).
        // Guarded by the Light does the same for a heal on the paladin himself, and for nobody else.
        if (ctx.victim.GetObjectGuid() != ctx.caster.GetObjectGuid())
        {
            if (SpellAuraHolder* rank = SelflessHealerRank(ctx.caster))
            {
                ctx.doneTotalMod *= Paladin::SelflessHealerFactor(AuraHandle(*rank).Amount(EFFECT_INDEX_0),
                                                                  SummedModifier(ctx));
            }
        }
        else if (int32 const guarded = Paladin::GuardedByTheLightPercent(ctx.caster))
        {
            ctx.doneTotalMod *= Paladin::GuardedByTheLightFactor(guarded, SummedModifier(ctx));
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// 85803, 85804: no event reaches the talent's proc. The second effect of each rank is a dummy aura that names
    /// Selfless (90811) as its trigger spell in the client data, and the engine's dummy proc casts the spell such an
    /// aura names at each positive spell the paladin casts, with the buff's own base points of 0: an inert holder, whose
    /// stack the explicit cast of the after-cast row below then takes in place of a new holder (a holder of a spell by
    /// the same caster, with a stack limit of 1, never reads the amount of the one that joins it), so the buff would
    /// never carry its percent. The buff is the after-cast row's alone.
    SpellHandlerOutcome<bool> SelflessHealerCheckProc(CheckProcContext& /*ctx*/)
    {
        return SpellHandlerOutcome<bool>::Return(false);
    }

    /// 85673, once the cast is over: with Selfless Healer, a cast at a unit other than himself (an explicit target;
    /// none is himself) that spent Holy Power gives him the damage buff at the talent's percent for each charge spent
    /// (the Holy Power the cast's cost took, 3 under Divine Purpose). The buff's aura is made from the base points the
    /// cast gives it. Eternal Glory's refund of a paid cast's Holy Power comes first, for a heal on himself too.
    SpellHandlerOutcome<void> WordOfGloryAfterCast(AfterCastContext& ctx)
    {
        // Eternal Glory counts for a heal on himself too, so it comes before the return for no other target
        Paladin::EternalGloryAfterCast(ctx);
        uint32 const spent = ctx.UsedHolyPower();
        if (!ctx.target || ctx.target == &ctx.caster || spent == 0)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        if (SpellAuraHolder* rank = SelflessHealerRank(ctx.caster))
        {
            int32 const perCharge = AuraHandle(*rank).Amount(EFFECT_INDEX_1);
            if (perCharge > 0)
            {
                int32 const basePoints[MAX_EFFECT_INDEX] = { perCharge * int32(spent), 0, 0 };
                ctx.CastTriggered(ctx.caster, SELFLESS, basePoints);
            }
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// 85673, after the heal is dealt (the hit's effects and the add of its holder come before it): the heal over time
    /// the hit put on the friend, which only Glyph of the Long Word leaves (the pre-hit row below), stands with the
    /// amount the apply step made, one tick with the spell power share and the done percents. The row multiplies it by
    /// the charges in the cast's word, so each charge counts its tick, its share and the percents once. SetAmount
    /// writes the number alone: ChangeAmount applies the aura again, and the apply would add the share and the percents
    /// a second time. The holder's script word at effect 1 marks one multiplied already (the charges it was), so a
    /// holder an earlier cast left, when this hit put none on, is left as it is; a holder this hit made holds 0 there.
    /// First, a heal on the paladin himself that wasted something becomes Guarded by the Light's shield.
    SpellHandlerOutcome<void> WordOfGloryAfterHit(AfterHitContext& ctx)
    {
        Paladin::GuardedShieldFromHeal(ctx);
        SpellAuraHolder* holder = ctx.target.Auras().GetSpellAuraHolder(WORD_OF_GLORY, ctx.caster.GetObjectGuid());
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
        if (!ctx.caster.Auras().HasAura(GLYPH_OF_THE_LONG_WORD))
        {
            ctx.SkipEffect(EFFECT_INDEX_1);
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// 85673 as it goes off, after the cost is taken and before its heal: the cast uses up the caster's Divine
    /// Purpose, which made it free and counted as 3 Holy Power. With Eternal Glory, a free cast whose roll lands keeps
    /// the Divine Purpose (Paladin::EternalGloryLaunch).
    SpellHandlerOutcome<void> WordOfGloryLaunch(LaunchContext& ctx)
    {
        if (!Paladin::EternalGloryLaunch(ctx))
        {
            Paladin::SpendDivinePurpose(ctx);
        }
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
    rows += RegisterScript<AfterCastHook>(registry, WORD_OF_GLORY, &WordOfGloryAfterCast) ? 1 : 0;
    rows += RegisterRanks<CheckProcHook>(registry, SELFLESS_HEALER_RANKS, &SelflessHealerCheckProc);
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

float Paladin::SelflessHealerFactor(int32 percent, float summedModifier)
{
    float const engineSum = 1.0f + summedModifier;
    if (engineSum <= 0.0f)
    {
        return 1.0f;
    }
    return (engineSum + float(percent) / 100.0f) / engineSum;
}
