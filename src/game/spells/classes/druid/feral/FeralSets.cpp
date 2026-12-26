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

#include "spells/classes/druid/feral/FeralSets.h"
#include "combat/ForcedProcRoll.h"
#include "combat/SpellBonus.h"
#include "data/dbc/DBCStores.h"
#include "data/dbc/DBCStructure.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "spells/SpellScriptQueries.h"
#include "spells/data/SpellMgr.h"
#include "spells/hooks/AfterCastHook.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/AuraRemoveHook.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/hooks/Register.h"

#include <algorithm>
#include <iterator>

namespace
{
    uint32 const RAKE = 1822;
    uint32 const RIP = 1079;
    uint32 const LACERATE = 33745;
    uint32 const MAIM = 22570;
    uint32 const SAVAGE_ROAR = 52610;
    uint32 const SHRED = 5221;
    uint32 const MANGLE_CAT = 33876;
    uint32 const MANGLE_BEAR = 33878;
    uint32 const MAUL = 6807;
    uint32 const BERSERK = 50334;
    /// What Berserk casts beside itself: it runs out with it.
    uint32 const BERSERK_MANGLE = 58923;

    uint32 const TIER_8_TWO = 64752;
    uint32 const TIER_11_FOUR = 90165;
    uint32 const STRENGTH_OF_THE_PANTHER = 90166;
    uint32 const TIER_12_TWO = 99001;
    uint32 const FIERY_CLAWS = 99002;
    uint32 const TIER_12_FOUR = 99009;
    uint32 const SMOKESCREEN = 99011;

    bool Landed(uint32 procEx)
    {
        return (procEx & (PROC_EX_NORMAL_HIT | PROC_EX_CRITICAL_HIT)) != 0;
    }

    /// Whether the event is a hit that landed with one of `spells`.
    template <size_t N>
    bool LandedWith(CheckProcContext const& ctx, uint32 const (&spells)[N])
    {
        return ctx.procSpell && Landed(ctx.procEx) &&
               std::find(std::begin(spells), std::end(spells), ctx.procSpell->ID) != std::end(spells);
    }

    /// Tier 11, four pieces: its only effect is the Survival Instincts modifier, so no class mask names Mangle (Cat).
    SpellHandlerOutcome<bool> PantherCheck(CheckProcContext& ctx)
    {
        static uint32 const MANGLE[] = { MANGLE_CAT };
        return SpellHandlerOutcome<bool>::Return(LandedWith(ctx, MANGLE));
    }

    SpellHandlerOutcome<SpellAuraProcResult> PantherProc(OnProcContext& ctx)
    {
        return SpellHandlerOutcome<SpellAuraProcResult>::Return(
            ctx.CastTriggered(ctx.caster, STRENGTH_OF_THE_PANTHER) ? SPELL_AURA_PROC_OK : SPELL_AURA_PROC_FAILED);
    }

    SpellHandlerOutcome<bool> FieryClawsCheck(CheckProcContext& ctx)
    {
        static uint32 const STRIKES[] = { MANGLE_CAT, MANGLE_BEAR, MAUL, SHRED };
        return SpellHandlerOutcome<bool>::Return(LandedWith(ctx, STRIKES));
    }

    /// Tier 12, two pieces: the aura's percent of the strike's damage burns over Fiery Claws' duration. The engine
    /// adds what a running burn has left to the new one, as it does for Ignite.
    SpellHandlerOutcome<SpellAuraProcResult> FieryClawsProc(OnProcContext& ctx)
    {
        typedef SpellHandlerOutcome<SpellAuraProcResult> Outcome;
        SpellEntry const* burn = sSpellStore.LookupEntry(FIERY_CLAWS);
        SpellEffectEntry const* effect = burn ? burn->GetSpellEffect(EFFECT_INDEX_0) : NULL;
        int32 const duration = burn ? GetSpellDuration(burn) : 0;
        if (!ctx.victim || !ctx.victim->IsAlive() || ctx.triggerAmount <= 0 || !effect || !effect->EffectAuraPeriod ||
            duration <= 0)
        {
            return Outcome::Return(SPELL_AURA_PROC_FAILED);
        }
        float const taken = Spells::DamageTakenMultiplier(*ctx.victim, ctx.caster, *burn);
        int32 const tick = Druid::FieryClawsTick(ctx.damage, taken, uint32(ctx.triggerAmount),
                                                 uint32(duration) / effect->EffectAuraPeriod);
        if (tick <= 0)
        {
            return Outcome::Return(SPELL_AURA_PROC_FAILED);
        }
        int32 const basePoints[MAX_EFFECT_INDEX] = { tick, 0, 0 };
        return Outcome::Return(ctx.CastTriggered(*ctx.victim, FIERY_CLAWS, basePoints) ? SPELL_AURA_PROC_OK
                                                                                       : SPELL_AURA_PROC_FAILED);
    }

    /// Tier 8, two pieces: the periodic damage of Rake, Rip and Lacerate and of no other bleed. The client's own
    /// chance has been rolled by now.
    SpellHandlerOutcome<bool> ClearcastingCheck(CheckProcContext& ctx)
    {
        uint32 const spell = ctx.procSpell ? ctx.procSpell->ID : 0;
        return SpellHandlerOutcome<bool>::Return(spell == RAKE || spell == RIP || spell == LACERATE);
    }

    SpellHandlerOutcome<void> Finisher(AfterCastContext& ctx)
    {
        Druid::FinisherLanded(ctx);
        return SpellHandlerOutcome<void>::Continue();
    }
}

int32 Druid::FieryClawsTick(uint32 dealt, float taken, uint32 percent, uint32 ticks)
{
    float const base = taken > 0.0f ? float(uint32(float(dealt) / taken + 0.5f)) : float(dealt);
    return Combat::DotShareTick(base, percent, ticks);
}

int32 Druid::FinisherChance(float perPoint, uint32 comboPoints)
{
    return std::min(100, int32(perPoint * float(comboPoints)));
}

void Druid::FinisherLanded(AfterCastContext& ctx)
{
    if (!ctx.enemiesHit && ctx.spell.ID != SAVAGE_ROAR)
    {
        return;
    }
    SpellAuraHolder* set = ctx.caster.Auras().GetSpellAuraHolder(TIER_12_FOUR);
    SpellEntry const* bonus = sSpellStore.LookupEntry(TIER_12_FOUR);
    SpellEffectEntry const* effect = bonus ? bonus->GetSpellEffect(EFFECT_INDEX_0) : NULL;
    if (!set || !effect)
    {
        return;
    }
    // the client's own two numbers: the seconds are the effect's value and the chance is its points a combo point, so
    // neither is read from the computed value, which would add one to the other
    int32 const chance = FinisherChance(effect->EffectPointsPerResource, ctx.UsedComboPoints());
    int32 const ms = effect->CalculateSimpleValue() * IN_MILLISECONDS;
    if (!Combat::ProcChanceLands(ctx.caster.GetObjectGuid(), TIER_12_FOUR, float(chance)))
    {
        return;
    }
    for (uint32 berserk : { BERSERK, BERSERK_MANGLE })
    {
        if (SpellAuraHolder* holder = ctx.caster.Auras().GetSpellAuraHolder(berserk))
        {
            AuraHandle(*holder).Lengthen(ms);
        }
    }
}

void Druid::BarkskinRanOut(AuraRemoveContext& ctx)
{
    if (ctx.mode == AURA_REMOVE_BY_EXPIRE && ctx.target.Auras().HasAura(TIER_12_FOUR))
    {
        ctx.CastTriggered(ctx.target, SMOKESCREEN);
    }
}

uint32 Druid::RegisterFeralSets(SpellHandlerRegistry& registry)
{
    uint32 rows = RegisterScript<CheckProcHook>(registry, TIER_11_FOUR, &PantherCheck) ? 1 : 0;
    rows += RegisterScript<OnProcHook>(registry, TIER_11_FOUR, &PantherProc) ? 1 : 0;
    rows += RegisterScript<CheckProcHook>(registry, TIER_12_TWO, &FieryClawsCheck) ? 1 : 0;
    rows += RegisterScript<OnProcHook>(registry, TIER_12_TWO, &FieryClawsProc) ? 1 : 0;
    rows += RegisterScript<CheckProcHook>(registry, TIER_8_TWO, &ClearcastingCheck) ? 1 : 0;
    for (uint32 finisher : { RIP, MAIM, SAVAGE_ROAR })
    {
        rows += RegisterScript<AfterCastHook>(registry, finisher, &Finisher) ? 1 : 0;
    }
    return rows;
}
