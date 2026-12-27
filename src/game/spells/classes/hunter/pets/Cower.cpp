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

#include "spells/classes/hunter/pets/Cower.h"
#include "entities/unit/Unit.h"
#include "spells/hooks/AuraAmountHook.h"
#include "spells/hooks/Register.h"

namespace
{
    constexpr uint32 COWER = 1742;
    constexpr uint32 IMPROVED_COWER_RANK_1 = 53180;
    constexpr uint32 IMPROVED_COWER_RANK_2 = 53181;

    /// 1742's effect 1, the slow. The talent's own data cannot change it: its first rank's modifier names a class mask
    /// Cower is not in, and a pet takes no spell modifier of its own.
    SpellHandlerOutcome<void> ImprovedCower(AuraAmountContext& ctx)
    {
        if (ctx.effIndex == EFFECT_INDEX_1)
        {
            ctx.amount = Hunter::CowerSlow(ctx.amount, Hunter::HeldRankAmount(ctx.target,
                { IMPROVED_COWER_RANK_2, IMPROVED_COWER_RANK_1 }, EFFECT_INDEX_0));
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

int32 Hunter::CowerSlow(int32 slow, int32 amount)
{
    return slow * (100 + amount) / 100;
}

uint32 Hunter::RegisterCower(SpellHandlerRegistry& registry)
{
    return RegisterScript<AuraAmountHook>(registry, COWER, &ImprovedCower) ? 1 : 0;
}
