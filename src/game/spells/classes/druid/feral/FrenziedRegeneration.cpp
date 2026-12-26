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

#include "spells/classes/druid/feral/FrenziedRegeneration.h"
#include "data/dbc/DBCStructure.h"
#include "data/dbc/SharedDefines.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "entities/unit/UnitCombat.h"
#include "spells/hooks/AuraAmountHook.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/PeriodicTickHook.h"
#include "spells/hooks/Register.h"

#include <algorithm>

namespace
{
    constexpr uint32 FRENZIED_REGENERATION = 22842;
    constexpr uint32 FRENZIED_REGENERATION_HEAL = 22845;
    constexpr uint32 GLYPH_OF_FRENZIED_REGENERATION = 54810;
    /// 10 rage, in tenths: the most one tick takes.
    constexpr uint32 RAGE_A_TICK = 100;

    /// The effect whose value is the percent of maximum health the aura adds and lifts his health to.
    constexpr SpellEffectIndex HEALTH_EFFECT = EFFECT_INDEX_1;

    /// The health effect's amount: its percent of the maximum health he has without it. The flat health bonus of the
    /// aura's handler adds that amount and takes the same off again, and a saved aura keeps it. That bonus is raised by
    /// every percent of total health he holds, which his maximum holds already: it is taken out here.
    SpellHandlerOutcome<void> MaximumHealthAmount(AuraAmountContext& ctx)
    {
        if (ctx.effIndex == HEALTH_EFFECT && ctx.amount > 0)
        {
            float const totalPct = ctx.target.GetModifierValue(UNIT_MOD_HEALTH, TOTAL_PCT);
            ctx.amount = Druid::AddedMaximumHealth(ctx.target.GetMaxHealth(), ctx.amount, totalPct);
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// Once the aura is on, its maximum health with it: health below the percent is raised to it.
    SpellHandlerOutcome<void> LiftHealth(AuraApplyContext& ctx)
    {
        if (ctx.real)
        {
            int32 const percent = ctx.target.Combat().CalculateSpellDamage(&ctx.target, &ctx.spell, HEALTH_EFFECT);
            ctx.target.SetHealth(Druid::HealthLiftedTo(ctx.target.GetHealth(), ctx.target.GetMaxHealth(), percent));
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// Each second: up to 10 rage becomes health. With the glyph the rage stays and nothing heals.
    SpellHandlerOutcome<void> RageToHealth(PeriodicTickContext& ctx)
    {
        Unit& druid = ctx.target;
        if (druid.Auras().HasAura(GLYPH_OF_FRENZIED_REGENERATION) || druid.GetPowerType() != POWER_RAGE)
        {
            return SpellHandlerOutcome<void>::Return();
        }
        uint32 const rage = std::min(druid.GetPower(POWER_RAGE), RAGE_A_TICK);
        if (rage)
        {
            int32 const heal =
                Druid::FrenziedHeal(druid.GetMaxHealth(), rage, ctx.aura.Amount(EFFECT_INDEX_0));
            int32 const basePoints[MAX_EFFECT_INDEX] = { heal, 0, 0 };
            ctx.CastTriggeredByAura(druid, FRENZIED_REGENERATION_HEAL, basePoints);
            druid.ModifyPower(POWER_RAGE, -int32(rage));
        }
        return SpellHandlerOutcome<void>::Return();
    }
}

uint32 Druid::RegisterFrenziedRegeneration(SpellHandlerRegistry& registry)
{
    uint32 const ids[] = { FRENZIED_REGENERATION };
    return RegisterRanks<AuraAmountHook>(registry, ids, &MaximumHealthAmount) +
           RegisterRanks<AuraApplyHook>(registry, ids, &LiftHealth) +
           RegisterRanks<PeriodicTickHook>(registry, ids, &RageToHealth);
}

int32 Druid::AddedMaximumHealth(uint32 maxHealth, int32 percent, float totalPct)
{
    double const flat = double(maxHealth) * double(std::max<int32>(percent, 0)) / 100.0;
    return int32((totalPct > 0.0f ? flat / double(totalPct) : flat) + 0.5);
}

int32 Druid::FrenziedHeal(uint32 maxHealth, uint32 rageTenths, int32 hundredths)
{
    uint64 const rage = std::min<uint32>(rageTenths, RAGE_A_TICK);
    return int32(uint64(maxHealth) * rage * uint64(std::max<int32>(hundredths, 0)) / 100000);
}

uint32 Druid::HealthLiftedTo(uint32 health, uint32 maxHealth, int32 percent)
{
    return std::max<uint32>(health, uint32(uint64(maxHealth) * uint64(std::max<int32>(percent, 0)) / 100));
}
