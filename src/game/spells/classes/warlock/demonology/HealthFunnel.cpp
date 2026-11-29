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
#include "entities/Unit.h"
#include "spells/data/SpellMgr.h"

namespace
{
    /// Health Funnel.
    uint32 const HEALTH_FUNNEL[] = { 755 };

    /// The effect of Health Funnel that heals the demon every second (aura 20), whose tick the row runs on.
    SpellEffectIndex const HEAL_EFFECT = EFFECT_INDEX_0;

    /// The effect that holds the share of the warlock's maximum health a tick costs him (1).
    SpellEffectIndex const COST_EFFECT = EFFECT_INDEX_2;

    /// 755: a tick of the heal on the demon, whose aura the warlock cast. The warlock pays the cost of the third
    /// effect's percent (Warlock::HealthFunnelPay); the heal itself is the engine's. A tick whose cost killed him heals
    /// nothing: his death has ended the channel, and the demon's holder, locked while it ticks, is deleted after the
    /// tick. Nothing for another effect, a dummy tick, an aura with no caster or one that ticks on its own caster.
    SpellHandlerOutcome<void> FunnelTicks(PeriodicTickContext& ctx)
    {
        if (ctx.effIndex != HEAL_EFFECT || ctx.dummy || !ctx.caster || ctx.caster == &ctx.target)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        Warlock::HealthFunnelPay(*ctx.caster, ctx.spell, ctx.spell.CalculateSimpleValue(COST_EFFECT));
        if (!ctx.caster->IsAlive())
        {
            return SpellHandlerOutcome<void>::Return();
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Warlock::RegisterHealthFunnel(SpellHandlerRegistry& registry)
{
    return RegisterRanks<PeriodicTickHook>(registry, HEALTH_FUNNEL, &FunnelTicks);
}

uint32 Warlock::HealthFunnelCost(uint32 health, uint32 maxHealth, int32 percent)
{
    if (percent <= 0)
    {
        return 0;
    }
    uint32 const cost = uint32(uint64(maxHealth) * uint32(percent) / 100);
    return cost < health ? cost : health;
}

uint32 Warlock::HealthFunnelPay(Unit& warlock, SpellEntry const& spell, int32 percent)
{
    uint32 const health = warlock.GetHealth();
    uint32 const cost = HealthFunnelCost(health, warlock.GetMaxHealth(), percent);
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
    warlock.SendSpellNonMeleeDamageLog(&warlock, spell.ID, cost, school, 0, 0, false, 0, false);
    warlock.DealDamage(&warlock, cost, NULL, SELF_DAMAGE, school, NULL, false);
    return cost;
}
