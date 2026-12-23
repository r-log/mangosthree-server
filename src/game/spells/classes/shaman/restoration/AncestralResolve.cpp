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

#include "spells/classes/shaman/restoration/AncestralResolve.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitCasting.h"
#include "spells/hooks/AbsorbHook.h"
#include "spells/hooks/Register.h"

#include <cstdint>

namespace
{
    /// Ancestral Resolve, ranks 1 and 2: the absorb effect 0 holds the percent (5, 10).
    uint32 const ANCESTRAL_RESOLVE_RANKS[] = { 77829, 77830 };

    /// 77829, 77830: the shield is never spent. While the shaman casts (a cast in progress or a channel) the blow's
    /// remaining damage loses the rank's percent; otherwise the blow is whole.
    SpellHandlerOutcome<void> AncestralResolveAbsorbs(AbsorbContext& ctx)
    {
        if (ctx.target.Casting().IsNonMeleeSpellCasted(false))
        {
            ctx.remaining -= Shaman::AncestralResolveCut(ctx.remaining, ctx.aura.Amount(ctx.effIndex));
        }
        return SpellHandlerOutcome<void>::Return();
    }
}

uint32 Shaman::RegisterAncestralResolve(SpellHandlerRegistry& registry)
{
    return RegisterRanks<AbsorbHook>(registry, ANCESTRAL_RESOLVE_RANKS, &AncestralResolveAbsorbs);
}

int32 Shaman::AncestralResolveCut(int32 remaining, int32 percent)
{
    if (remaining <= 0 || percent <= 0)
    {
        return 0;
    }
    if (percent >= 100)
    {
        return remaining;
    }
    return int32(int64_t(remaining) * percent / 100);
}
