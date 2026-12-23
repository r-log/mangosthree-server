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

#include "spells/classes/warlock/demonology/HealthFunnel.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "entities/unit/UnitCombat.h"
#include "spells/data/SpellMgr.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/AuraRemoveHook.h"
#include "spells/hooks/PeriodicTickHook.h"
#include "spells/hooks/Register.h"

namespace
{
    /// Health Funnel.
    uint32 const HEALTH_FUNNEL[] = { 755 };

    /// The effect of Health Funnel that heals the demon every second (aura 20), whose tick the row runs on.
    SpellEffectIndex const HEAL_EFFECT = EFFECT_INDEX_0;

    /// The effect that holds the share of the warlock's maximum health a tick costs him (1).
    SpellEffectIndex const COST_EFFECT = EFFECT_INDEX_2;

    /// Improved Health Funnel, rank 1 and rank 2: the passive aura of the warlock whose second effect is the modifier of
    /// the funnel's cost (-10 and -20 percent).
    uint32 const IMPROVED_HEALTH_FUNNEL_RANK_1 = 18703;
    uint32 const IMPROVED_HEALTH_FUNNEL_RANK_2 = 18704;
    SpellEffectIndex const COST_MODIFIER_EFFECT = EFFECT_INDEX_1;

    /// The auras that cut the damage the funnelled demon takes: 60955 (-15 percent) for rank 1, 60956 (-30 percent) for
    /// rank 2, both without a duration.
    uint32 const DAMAGE_CUT_RANK_1 = 60955;
    uint32 const DAMAGE_CUT_RANK_2 = 60956;

    /// The percent the warlock's Improved Health Funnel changes the funnel's cost by: the second effect of the highest
    /// rank he holds (-10 or -20), 0 when he holds none.
    int32 CostModifierOf(Unit const& warlock)
    {
        uint32 const ranks[] = { IMPROVED_HEALTH_FUNNEL_RANK_2, IMPROVED_HEALTH_FUNNEL_RANK_1 };
        for (uint32 rank : ranks)
        {
            if (SpellAuraHolder* holder = warlock.Auras().GetSpellAuraHolder(rank))
            {
                return AuraHandle(*holder).Amount(COST_MODIFIER_EFFECT);
            }
        }
        return 0;
    }

    /// 755: a tick of the heal on the demon, whose aura the warlock cast. The warlock pays the cost of the third
    /// effect's percent, cut by his Improved Health Funnel (Warlock::HealthFunnelPay); the heal itself is the engine's.
    /// A tick whose cost killed him heals nothing: his death has ended the channel, and the demon's holder, locked while
    /// it ticks, is deleted after the tick. Nothing for another effect, a dummy tick, an aura with no caster or one that
    /// ticks on its own caster.
    SpellHandlerOutcome<void> FunnelTicks(PeriodicTickContext& ctx)
    {
        if (ctx.effIndex != HEAL_EFFECT || ctx.dummy || !ctx.caster || ctx.caster == &ctx.target)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        Warlock::HealthFunnelPay(*ctx.caster, ctx.spell, ctx.spell.CalculateSimpleValue(COST_EFFECT),
                                 CostModifierOf(*ctx.caster));
        if (!ctx.caster->IsAlive())
        {
            return SpellHandlerOutcome<void>::Return();
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// 755: the funnel's aura lands on the demon (the holder whose target is not its caster: the warlock's own holder, of
    /// the second effect, is left alone). The demon casts the damage cut of the warlock's Improved Health Funnel
    /// (Warlock::ImprovedHealthFunnelAura) at itself, triggered, for the warlock as the cut's caster, so that the cut is
    /// not saved with the demon, and with the funnel as the spell that triggered it: the cut and the funnel share an icon,
    /// and a holder never removes the holder that triggered it (UnitAuras::RemoveNoStackAurasDueToAuraHolder). Nothing for the
    /// call before the holder is added (`real` false), for a warlock without the talent and for an aura with no caster.
    SpellHandlerOutcome<void> FunnelApplied(AuraApplyContext& ctx)
    {
        if (!ctx.real || !ctx.caster || ctx.caster == &ctx.target)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        uint32 const cut = Warlock::ImprovedHealthFunnelAura(
            ctx.caster->Auras().GetSpellAuraHolder(IMPROVED_HEALTH_FUNNEL_RANK_1) != NULL,
            ctx.caster->Auras().GetSpellAuraHolder(IMPROVED_HEALTH_FUNNEL_RANK_2) != NULL);
        if (cut)
        {
            ctx.target.CastSpell(&ctx.target, cut, true, NULL, NULL, ctx.aura.CasterGuid(), &ctx.spell);
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// 755: the funnel's aura leaves the demon, whatever the mode: the damage cuts of both ranks leave it too. Nothing
    /// for the holder of the warlock himself.
    SpellHandlerOutcome<void> FunnelEnded(AuraRemoveContext& ctx)
    {
        if (ctx.caster != &ctx.target)
        {
            ctx.RemoveAura(ctx.target, DAMAGE_CUT_RANK_1);
            ctx.RemoveAura(ctx.target, DAMAGE_CUT_RANK_2);
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Warlock::RegisterHealthFunnel(SpellHandlerRegistry& registry)
{
    return RegisterRanks<PeriodicTickHook>(registry, HEALTH_FUNNEL, &FunnelTicks) +
           RegisterRanks<AuraApplyHook>(registry, HEALTH_FUNNEL, &FunnelApplied) +
           RegisterRanks<AuraRemoveHook>(registry, HEALTH_FUNNEL, &FunnelEnded);
}

uint32 Warlock::HealthFunnelCost(uint32 health, uint32 maxHealth, int32 percent, int32 costModPercent)
{
    if (percent <= 0 || costModPercent <= -100)
    {
        return 0;
    }
    // maxHealth * percent * (100 + costModPercent) / 10000, the fraction cut off, split so that no part overflows: the
    // product of the first two fits 64 bits, its quotient by 10000 times the factor does for any factor a talent gives
    uint64 const whole = uint64(maxHealth) * uint32(percent);
    uint64 const factor = uint64(100 + int64(costModPercent));
    uint64 const cost = whole / 10000 * factor + whole % 10000 * factor / 10000;
    return cost < uint64(health) ? uint32(cost) : health;
}

uint32 Warlock::HealthFunnelPay(Unit& warlock, SpellEntry const& spell, int32 percent, int32 costModPercent)
{
    uint32 const health = warlock.GetHealth();
    uint32 const cost = HealthFunnelCost(health, warlock.GetMaxHealth(), percent, costModPercent);
    if (!cost)
    {
        return 0;
    }
    if (cost < health)
    {
        warlock.ModifyHealth(-int32(cost));
        return cost;
    }
    // The cost takes all the health he has left, and kills him: through the engine's self-damage path (a fall's), so
    // that the death is a real one (his death state, the channel ended, the demon dismissed), with the funnel's line.
    SpellSchoolMask const school = GetSpellSchoolMask(&spell);
    warlock.Combat().SendSpellNonMeleeDamageLog(&warlock, spell.ID, cost, school, 0, 0, false, 0, false);
    warlock.Combat().DealDamage(&warlock, cost, NULL, SELF_DAMAGE, school, NULL, false);
    return cost;
}

uint32 Warlock::ImprovedHealthFunnelAura(bool rank1, bool rank2)
{
    if (rank2)
    {
        return DAMAGE_CUT_RANK_2;
    }
    return rank1 ? DAMAGE_CUT_RANK_1 : 0;
}
