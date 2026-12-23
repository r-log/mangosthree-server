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

#include "spells/classes/warlock/destruction/SearingPain.h"
#include "spells/classes/warlock/affliction/DeathsEmbrace.h"
#include "spells/classes/warlock/demonology/Soulburn.h"
#include "entities/unit/Unit.h"
#include "data/dbc/DBCStores.h"
#include "spells/hooks/AfterHitHook.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/CritChanceHook.h"
#include "spells/hooks/Register.h"
#include "entities/unit/UnitAuras.h"

namespace
{
    /// Searing Pain.
    uint32 const SEARING_PAIN[] = { 5676 };

    /// Improved Searing Pain's two ranks, lowest first: the first effect of each holds the percent, the first rank's
    /// second the percent of health.
    uint32 const IMPROVED_SEARING_PAIN_RANKS[] = { 17927, 17929 };
    SpellEffectIndex const CHANCE_EFFECT = EFFECT_INDEX_0;
    SpellEffectIndex const THRESHOLD_EFFECT = EFFECT_INDEX_1;

    /// Soulburn: its holder raises Searing Pain's critical chance and is used up when the cast lands.
    uint32 const SOULBURN = 74434;

    /// Soulburn: Searing Pain, the aura of +50 critical chance on Searing Pain the warlock casts at himself once the
    /// Soulburn cast has landed.
    uint32 const SOULBURN_SEARING_PAIN = 79440;

    /// What Soulburn adds to the critical chance of the Searing Pain it is held for: Searing Pain's text, "Soulburn:
    /// Increases the critical effect chance of your next Searing Pain by 100%", and the 74434 class description,
    /// "Searing Pain: 100% critical strike chance". The client's data holds the 100 in no effect.
    int32 const SOULBURN_CRIT = 100;

    /// The amount of the highest rank of Improved Searing Pain `caster` holds; 0 for none.
    int32 ImprovedSearingPainAmount(Unit const& caster)
    {
        for (int32 rank = int32(sizeof(IMPROVED_SEARING_PAIN_RANKS) / sizeof(IMPROVED_SEARING_PAIN_RANKS[0])) - 1; rank >= 0; --rank)
        {
            if (SpellAuraHolder* holder = caster.Auras().GetSpellAuraHolder(IMPROVED_SEARING_PAIN_RANKS[rank]))
            {
                return AuraHandle(*holder).Amount(CHANCE_EFFECT);
            }
        }
        return 0;
    }

    /// 5676: the critical chance of Searing Pain, rolled with the hit's damage. The talent's amount is added while the
    /// victim is at or below the percent of its health when the chance is rolled, and Soulburn's 100 while the caster holds
    /// it, so that the cast under Soulburn reads it before its after-hit row uses Soulburn up.
    SpellHandlerOutcome<void> SearingPainCrit(CritChanceContext& ctx)
    {
        bool const low = Warlock::AtOrBelowPercent(ctx.victim.GetHealth(), ctx.victim.GetMaxHealth(),
                                                   Warlock::ImprovedSearingPainThreshold());
        ctx.critChance += float(Warlock::SearingPainCritBonus(ImprovedSearingPainAmount(ctx.caster), low,
                                                              ctx.caster.Auras().HasAura(SOULBURN)));
        return SpellHandlerOutcome<void>::Continue();
    }

    /// 5676: Searing Pain's damage has landed (the engine never runs this row for a miss, so Soulburn stays then). A
    /// warlock under Soulburn has it used up and casts 79440 at himself, triggered.
    SpellHandlerOutcome<void> SearingPainHit(AfterHitContext& ctx)
    {
        if (!ctx.heal && Warlock::ConsumeSoulburn(ctx.caster))
        {
            ctx.CastTriggered(ctx.caster, SOULBURN_SEARING_PAIN);
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Warlock::RegisterSearingPain(SpellHandlerRegistry& registry)
{
    return RegisterRanks<CritChanceHook>(registry, SEARING_PAIN, &SearingPainCrit) +
           RegisterRanks<AfterHitHook>(registry, SEARING_PAIN, &SearingPainHit);
}

int32 Warlock::ImprovedSearingPainThreshold()
{
    SpellEntry const* spell = sSpellStore.LookupEntry(IMPROVED_SEARING_PAIN_RANKS[0]);
    return spell ? spell->CalculateSimpleValue(THRESHOLD_EFFECT) : 0;
}

int32 Warlock::SearingPainCritBonus(int32 rankAmount, bool atOrBelowThreshold, bool soulburn)
{
    int32 bonus = 0;
    if (atOrBelowThreshold && rankAmount > 0)
    {
        bonus += rankAmount;
    }
    if (soulburn)
    {
        bonus += SOULBURN_CRIT;
    }
    return bonus;
}
