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

#include "spells/classes/warlock/destruction/BurningEmbers.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "entities/unit/UnitCombat.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/hooks/Register.h"

#include <cstdint>

namespace
{
    /// Burning Embers' two ranks (the talent's ranks in the client's data, in order): the first effect holds the percent of
    /// the hit the ember adds (25 and 50), the second the flat part of the cap.
    uint32 const FIRST_RANK = 91986;
    uint32 const SECOND_RANK = 85112;
    uint32 const BURNING_EMBERS[] = { FIRST_RANK, SECOND_RANK };

    /// The ember: a periodic fire damage effect of 7 s, one tick a second.
    uint32 const BURNING_EMBER = 85421;

    /// Soul Fire, the spell whose hit the talent's on-proc row answers.
    uint32 const SOUL_FIRE = 6353;

    /// The ticks of the ember: its seven seconds at one tick a second. The client's text divides the cap and the share of
    /// a hit by them ("(...)/7").
    int64 const EMBER_TICKS = 7;

    /// The tenths of the warlock's spell power each rank of the talent allows a whole ember: the client's text reads
    /// "$SP*0.7" for rank 1 and "$SP*1.4" for rank 2.
    int64 const EMBER_SPELL_POWER_TENTHS_PER_RANK = 7;

    /// The tenths in a whole.
    int64 const TENTHS = 10;

    /// The percent a share is of.
    int64 const PERCENT = 100;

    /// The effect of the talent that holds the cap's flat part.
    SpellEffectIndex const FLAT_CAP_EFFECT = EFFECT_INDEX_1;

    typedef SpellHandlerOutcome<SpellAuraProcResult> ProcOutcome;

    /// `value` cut to what an int32 holds.
    int32 ToInt32(int64 value)
    {
        return value > INT32_MAX ? INT32_MAX : value < INT32_MIN ? INT32_MIN : int32(value);
    }

    /// 91986, 85112: Burning Embers: the on-proc row. CANT_TRIGGER for an effect but the first (the second, the cap's
    /// flat part, reaches the row for the same hit and has nothing to do), for an event with no unit it hit and for a
    /// spell that is not Soul Fire. FAILED when the talent holds no percent or the hit dealt nothing (a hit absorbed in
    /// full), when the spell is no rank of the talent, and when no tick lands; otherwise the warlock casts the ember at
    /// the unit with the new tick as its base points, triggered by the talent's aura (the aura's caster is the ember's:
    /// the warlock), and the row answers OK, or FAILED when the cast was not made (the unit died). Return: the engine's
    /// dummy handler, which casts nothing for the aura, does not run.
    ProcOutcome BurningEmbersProcs(OnProcContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_0 || !ctx.victim || !ctx.procSpell || ctx.procSpell->ID != SOUL_FIRE)
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_CANT_TRIGGER);
        }
        uint32 const rank = Warlock::BurningEmbersRank(ctx.spell.ID);
        if (!rank || ctx.triggerAmount <= 0 || ctx.damage == 0)
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
        }
        int32 const tick = Warlock::EmberTickAfterHit(ctx.caster, *ctx.victim, ctx.damage, rank, ctx.triggerAmount,
                                                      ctx.aura.Amount(FLAT_CAP_EFFECT));
        if (tick <= 0)
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
        }
        int32 const basePoints[MAX_EFFECT_INDEX] = { tick, 0, 0 };
        return ProcOutcome::Return(ctx.CastTriggered(*ctx.victim, BURNING_EMBER, basePoints) ? SPELL_AURA_PROC_OK
                                                                                           : SPELL_AURA_PROC_FAILED);
    }
}

uint32 Warlock::RegisterBurningEmbers(SpellHandlerRegistry& registry)
{
    return RegisterRanks<OnProcHook>(registry, BURNING_EMBERS, &BurningEmbersProcs);
}

uint32 Warlock::BurningEmberSpell()
{
    return BURNING_EMBER;
}

uint32 Warlock::BurningEmbersRank(uint32 talentSpellId)
{
    switch (talentSpellId)
    {
        case FIRST_RANK:
            return 1;
        case SECOND_RANK:
            return 2;
        default:
            return 0;
    }
}

SpellAuraHolder* Warlock::BurningEmbersTalentOf(Unit& warlock, uint32& rank)
{
    // the ranks replace each other, so at most one stands; the second is asked first all the same
    if (SpellAuraHolder* second = warlock.Auras().GetSpellAuraHolder(SECOND_RANK))
    {
        rank = 2;
        return second;
    }
    if (SpellAuraHolder* first = warlock.Auras().GetSpellAuraHolder(FIRST_RANK))
    {
        rank = 1;
        return first;
    }
    return NULL;
}

int32 Warlock::EmberCap(int32 spellPower, uint32 rank, int32 flatCap)
{
    int64 const power = spellPower > 0 ? spellPower : 0;
    int64 const flat = flatCap > 0 ? flatCap : 0;
    return ToInt32((power * EMBER_SPELL_POWER_TENTHS_PER_RANK / TENTHS * int64(rank) + flat) / EMBER_TICKS);
}

int32 Warlock::BurningEmberTick(int32 damage, int32 percent, uint32 rank, int32 spellPower, int32 flatCap, int32 currentTick)
{
    int64 const share = damage > 0 && percent > 0 ? int64(damage) * percent / PERCENT / EMBER_TICKS : 0;
    int64 tick = (currentTick > 0 ? int64(currentTick) : 0) + share;
    int64 const cap = EmberCap(spellPower, rank, flatCap);
    if (cap > 0 && tick > cap)
    {
        tick = cap;
    }
    return ToInt32(tick);
}

int32 Warlock::EmberTickAfterHit(Unit& warlock, Unit& victim, uint32 damage, uint32 rank, int32 percent, int32 flatCap)
{
    int32 current = 0;
    if (SpellAuraHolder* ember = victim.Auras().GetSpellAuraHolder(BURNING_EMBER, warlock.GetObjectGuid()))
    {
        current = AuraHandle(*ember).Amount(EFFECT_INDEX_0);
    }
    int32 const spellPower = warlock.Combat().SpellBaseDamageBonusDone(SPELL_SCHOOL_MASK_FIRE);
    return BurningEmberTick(ToInt32(damage), percent, rank, spellPower, flatCap, current);
}
