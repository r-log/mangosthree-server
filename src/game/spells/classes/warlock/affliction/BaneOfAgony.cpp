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

#include "spells/classes/warlock/affliction/BaneOfAgony.h"
#include "entities/unit/Unit.h"
#include "spells/hooks/PeriodicTickHook.h"
#include "spells/hooks/Register.h"

namespace
{
    /// Bane of Agony: its first effect is the periodic damage.
    uint32 const BANE_OF_AGONY[] = { 980 };

    /// The ramp in elevenths of the middle tick, from the retail 4.3.4 sniff's two runs (442 / 487 / 532 from packet
    /// 129225, 747 / 822 / 897 from packet 147094): the weak ticks 10/11 and the strong ticks 12/11 of the middle one.
    uint32 const ELEVENTHS = 11;
    uint32 const WEAK_ELEVENTHS = 10;
    uint32 const MIDDLE_ELEVENTHS = 11;
    uint32 const STRONG_ELEVENTHS = 12;

    /// The last weak tick (ticks 1 to 4) and the first strong one (9 on, the glyph's ticks 13 and 14 too).
    uint32 const LAST_WEAK_TICK = 4;
    uint32 const FIRST_STRONG_TICK = 9;

    /// 980: Bane of Agony's tick. The first effect's damage, before the target's damage-taken step and the crit, is
    /// scaled by the number of the tick the aura makes (Warlock::BaneOfAgonyTick); the engine deals the tick.
    SpellHandlerOutcome<void> AgonyTicks(PeriodicTickContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_0 || ctx.dummy)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        ctx.amount = Warlock::BaneOfAgonyTick(ctx.amount, ctx.aura.Ticks(EFFECT_INDEX_0));
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Warlock::RegisterBaneOfAgony(SpellHandlerRegistry& registry)
{
    return RegisterRanks<PeriodicTickHook>(registry, BANE_OF_AGONY, &AgonyTicks);
}

uint32 Warlock::BaneOfAgonyElevenths(uint32 tick)
{
    if (tick == 0)
    {
        return MIDDLE_ELEVENTHS;
    }
    if (tick <= LAST_WEAK_TICK)
    {
        return WEAK_ELEVENTHS;
    }
    return tick >= FIRST_STRONG_TICK ? STRONG_ELEVENTHS : MIDDLE_ELEVENTHS;
}

uint32 Warlock::BaneOfAgonyTick(uint32 amount, uint32 tick)
{
    return uint32(uint64(amount) * BaneOfAgonyElevenths(tick) / ELEVENTHS);
}
