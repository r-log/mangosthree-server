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

#include "spells/classes/paladin/retribution/JudgementsOfTheBold.h"
#include "spells/data/SpellMgr.h"
#include "entities/unit/Unit.h"
#include "data/dbc/DBCStructure.h"
#include "spells/hooks/AfterCastHook.h"
#include "spells/hooks/AuraAmountHook.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/PeriodicTickHook.h"
#include "spells/hooks/Register.h"
#include "entities/unit/UnitAuras.h"

namespace
{
    /// Judgements of the Bold, the passive the talent is, and the aura it gives: the periodic energize of mana.
    uint32 const JUDGEMENTS_OF_THE_BOLD = 89901;
    uint32 const BOLD_MANA = 89906;

    /// 89906's one effect, the periodic energize whose amount is the percent of the paladin's base mana over its ticks.
    SpellEffectIndex const TICK_EFFECT = EFFECT_INDEX_0;

    /// 89906 effect 0: each tick gives a tenth of the effect's percent (25) of the caster's base mana, as the aura's
    /// text reads, "Gain $s1% of your base mana over $d". The percent and the ticks are the spell's own data; the
    /// engine's own tick (SPELL_AURA_PERIODIC_ENERGIZE) pays the amount as it stands, unscaled.
    SpellHandlerOutcome<void> BoldTickAmount(AuraAmountContext& ctx)
    {
        if (ctx.effIndex != TICK_EFFECT || !ctx.caster)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        SpellEffectEntry const* tick = ctx.spell.GetSpellEffect(TICK_EFFECT);
        uint32 const ticks = Paladin::BoldTicks(GetSpellDuration(&ctx.spell), tick ? tick->EffectAuraPeriod : 0);
        if (ticks)
        {
            ctx.amount = Paladin::BoldTickMana(ctx.caster->GetCreateMana(), ctx.amount, ticks);
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// 89906's tick pays the whole mana the percent has reached at this tick less what the ticks before it paid, so the
    /// fraction is carried: retail 4.3.4 alternates 585 and 586 at level 85 (retail sniff, build 15595).
    SpellHandlerOutcome<void> BoldTick(PeriodicTickContext& ctx)
    {
        SpellEffectEntry const* tick = ctx.spell.GetSpellEffect(TICK_EFFECT);
        if (ctx.effIndex != TICK_EFFECT || !ctx.caster || !tick)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        uint32 const ticks = Paladin::BoldTicks(GetSpellDuration(&ctx.spell), tick->EffectAuraPeriod);
        if (ticks)
        {
            ctx.amount = Paladin::BoldTickManaAt(ctx.caster->GetCreateMana(), tick->CalculateSimpleValue(), ticks,
                                                 ctx.aura.Ticks(TICK_EFFECT));
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Paladin::RegisterJudgementsOfTheBold(SpellHandlerRegistry& registry)
{
    uint32 rows = RegisterScript<AuraAmountHook>(registry, BOLD_MANA, &BoldTickAmount) ? 1 : 0;
    rows += RegisterScript<PeriodicTickHook>(registry, BOLD_MANA, &BoldTick) ? 1 : 0;
    return rows;
}

uint32 Paladin::BoldTickManaAt(uint32 baseMana, int32 percent, uint32 ticks, uint32 tick)
{
    if (!ticks || !tick || percent <= 0)
    {
        return 0;
    }
    uint64 const whole = uint64(baseMana) * uint64(percent);
    uint64 const divisor = 100ull * uint64(ticks);
    return uint32(whole * tick / divisor - whole * (tick - 1) / divisor);
}

void Paladin::JudgementsOfTheBoldAfter(AfterCastContext& ctx)
{
    if (ctx.caster.Auras().HasAura(JUDGEMENTS_OF_THE_BOLD))
    {
        ctx.CastTriggered(ctx.caster, BOLD_MANA);
    }
}

int32 Paladin::BoldTickMana(uint32 baseMana, int32 percent, uint32 ticks)
{
    if (!ticks || percent <= 0)
    {
        return 0;
    }
    // baseMana x percent / 100 / ticks, rounded to the nearest whole mana: half the divisor added before the division
    uint64 const whole = uint64(baseMana) * uint64(percent);
    uint64 const divisor = 100ull * uint64(ticks);
    return int32((whole + divisor / 2) / divisor);
}

uint32 Paladin::BoldTicks(int32 durationMs, uint32 periodMs)
{
    if (durationMs <= 0 || !periodMs)
    {
        return 0;
    }
    return uint32(durationMs) / periodMs;
}
