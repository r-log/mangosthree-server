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

#include "spells/classes/rogue/combat/Recuperate.h"
#include "entities/unit/Unit.h"
#include "spells/hooks/AuraAmountHook.h"
#include "spells/hooks/Register.h"

namespace
{
    uint32 const RECUPERATE = 73651;

    /// 73651's periodic heal holds a whole percent in the client data, and the two ranks of Improved Recuperate
    /// (79007, 79008) add thousandths of a percent in their dummy effect. The amount is made at the cast, so every
    /// tick of that cast heals the same.
    SpellHandlerOutcome<void> RecuperateAmount(AuraAmountContext& ctx)
    {
        if (ctx.effIndex == EFFECT_INDEX_0)
        {
            int32 const thousandths = Rogue::HeldRankAmount(ctx.target, { 79008, 79007 }, EFFECT_INDEX_0);
            ctx.amount = int32(Rogue::RecuperateTick(ctx.target.GetMaxHealth(), ctx.amount, thousandths));
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Rogue::RegisterRecuperate(SpellHandlerRegistry& registry)
{
    return RegisterScript<AuraAmountHook>(registry, RECUPERATE, &RecuperateAmount) ? 1 : 0;
}

float Rogue::RecuperateTick(uint32 maxHealth, int32 percent, int32 thousandths)
{
    return float(double(maxHealth) * (double(percent) * 1000.0 + thousandths) / 100000.0);
}
