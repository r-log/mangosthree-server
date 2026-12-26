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

#include "spells/classes/druid/feral/PredatoryStrikes.h"
#include "entities/unit/Unit.h"
#include "spells/hooks/CritChanceHook.h"
#include "spells/hooks/Register.h"

namespace
{
    uint32 const RAVAGE = 6785;
    uint32 const RAVAGE_STAMPEDE = 81170;
    /// The talent's ranks, the highest first: effect 0 is the critical chance, effect 1 the health it asks.
    uint32 const PREDATORY_STRIKES_2 = 16974;
    uint32 const PREDATORY_STRIKES_1 = 16972;

    SpellHandlerOutcome<void> HealthyTargetCrit(CritChanceContext& ctx)
    {
        uint32 const rank = Druid::HeldRank(ctx.caster, { PREDATORY_STRIKES_2, PREDATORY_STRIKES_1 });
        if (rank)
        {
            ctx.critChance = Druid::PredatoryStrikesCrit(
                ctx.critChance, Druid::HeldRankAmount(ctx.caster, { rank }, EFFECT_INDEX_0), ctx.victim.GetHealth(),
                ctx.victim.GetMaxHealth(), Druid::HeldRankAmount(ctx.caster, { rank }, EFFECT_INDEX_1));
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

float Druid::PredatoryStrikesCrit(float chance, int32 percent, uint32 health, uint32 maxHealth, int32 fromPercent)
{
    bool const healthy = maxHealth && uint64(health) * 100 >= uint64(maxHealth) * uint64(fromPercent);
    return healthy ? chance + float(percent) : chance;
}

uint32 Druid::RegisterPredatoryStrikes(SpellHandlerRegistry& registry)
{
    uint32 rows = RegisterScript<CritChanceHook>(registry, RAVAGE, &HealthyTargetCrit) ? 1 : 0;
    rows += RegisterScript<CritChanceHook>(registry, RAVAGE_STAMPEDE, &HealthyTargetCrit) ? 1 : 0;
    return rows;
}
