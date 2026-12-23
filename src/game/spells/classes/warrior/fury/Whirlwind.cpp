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

#include "spells/classes/warrior/fury/Whirlwind.h"
#include "entities/unit/Unit.h"
#include "spells/hooks/AfterCastHook.h"
#include "spells/hooks/Register.h"

namespace
{
    uint32 const MS_PER_SECOND = 1000;

    /// 1680 (Whirlwind), once the cast is over: the main hand hit four enemies or more, so the caster's cooldown of
    /// Whirlwind is cut by the third effect's seconds (his store rounds the cut up to whole seconds, his client is told
    /// the exact cut).
    SpellHandlerOutcome<void> WhirlwindAfterCast(AfterCastContext& ctx)
    {
        uint32 const cut = Warrior::WhirlwindCut(ctx.spell.CalculateSimpleValue(EFFECT_INDEX_2), ctx.enemiesHit);
        if (cut > 0)
        {
            ctx.ShortenCooldown(Warrior::WHIRLWIND, cut);
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Warrior::RegisterWhirlwind(SpellHandlerRegistry& registry)
{
    return RegisterScript<AfterCastHook>(registry, WHIRLWIND, &WhirlwindAfterCast);
}

uint32 Warrior::WhirlwindCut(int32 seconds, uint32 enemiesHit)
{
    if (seconds <= 0 || enemiesHit < WHIRLWIND_CUT_TARGETS)
    {
        return 0;
    }
    return uint32(seconds) * MS_PER_SECOND;
}
