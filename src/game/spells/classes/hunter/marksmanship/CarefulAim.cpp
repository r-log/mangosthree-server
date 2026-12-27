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

/**
 * @file CarefulAim.cpp
 * @brief Careful Aim: Steady Shot, Cobra Shot and both Aimed Shots against a target above the talent's health percent.
 */

#include "spells/classes/hunter/marksmanship/CarefulAim.h"
#include "spells/classes/hunter/Hunter.h"
#include "entities/unit/Unit.h"
#include "spells/hooks/CritChanceHook.h"
#include "spells/hooks/Register.h"

namespace
{
    uint32 const CAREFUL_AIM_1 = 34482;
    uint32 const CAREFUL_AIM_2 = 34483;
    /// Steady Shot, Cobra Shot, Aimed Shot and Aimed Shot!.
    uint32 const AIMED_SHOTS[] = { 56641, 77767, 19434, 82928 };

    /// The rank holds the critical chance in its first effect and the health percent in its second.
    SpellHandlerOutcome<void> RaiseCrit(CritChanceContext& ctx)
    {
        std::initializer_list<uint32> const ranks = { CAREFUL_AIM_2, CAREFUL_AIM_1 };
        if (Hunter::HeldRank(ctx.caster, ranks) &&
            Hunter::IsAboveHealth(ctx.victim.GetHealth(), ctx.victim.GetMaxHealth(),
                                  Hunter::HeldRankAmount(ctx.caster, ranks, EFFECT_INDEX_1)))
        {
            ctx.critChance += float(Hunter::HeldRankAmount(ctx.caster, ranks, EFFECT_INDEX_0));
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

bool Hunter::IsAboveHealth(uint64 health, uint64 maxHealth, int32 percent)
{
    return percent >= 0 && health * 100 > maxHealth * uint64(percent);
}

uint32 Hunter::RegisterCarefulAim(SpellHandlerRegistry& registry)
{
    return RegisterRanks<CritChanceHook>(registry, AIMED_SHOTS, &RaiseCrit);
}
