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

#include "spells/classes/deathknight/unholy/AntiMagicShell.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "entities/unit/UnitCombat.h"
#include "spells/hooks/AbsorbHook.h"
#include "spells/hooks/AuraAmountHook.h"
#include "spells/hooks/Register.h"

#include <algorithm>
#include <cstdint>

namespace
{
    /// The absorb aura is made with the pool as its amount: effect 1's percent of the knight's maximum health.
    SpellHandlerOutcome<void> AntiMagicShellPool(AuraAmountContext& ctx)
    {
        if (ctx.effIndex == EFFECT_INDEX_0)
        {
            int32 const percent = ctx.target.Combat().CalculateSpellDamage(&ctx.target, &ctx.spell, EFFECT_INDEX_1);
            ctx.amount = int32(uint64_t(ctx.target.GetMaxHealth()) * std::max(percent, 0) / 100);
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    bool HasMagicSuppression(Unit const& unit)
    {
        for (uint32 rank : DeathKnight::MAGIC_SUPPRESSION)
        {
            if (unit.Auras().HasAura(rank))
            {
                return true;
            }
        }
        return false;
    }

    /// The share is effect 0's value on the knight, so that Magic Suppression counts. The generic step then takes it
    /// from the blow and from the pool, and removes the shell once the pool is empty.
    SpellHandlerOutcome<void> AntiMagicShellAbsorbs(AbsorbContext& ctx)
    {
        int32 const percent = ctx.target.Combat().CalculateSpellDamage(&ctx.target, &ctx.spell, EFFECT_INDEX_0);
        ctx.absorb = DeathKnight::AntiMagicShellTakes(ctx.remaining, ctx.absorb, percent);

        // two tenths of runic power for every ten points taken, only with Magic Suppression
        int32 const power = int32(int64_t(ctx.absorb) * 2 / 10);
        if (power > 0 && HasMagicSuppression(ctx.target))
        {
            int32 const basePoints[MAX_EFFECT_INDEX] = { power, 0, 0 };
            ctx.CastTriggered(DeathKnight::ANTI_MAGIC_SHELL_POWER, basePoints);
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 DeathKnight::RegisterAntiMagicShell(SpellHandlerRegistry& registry)
{
    uint32 rows = 0;
    rows += RegisterScript<AuraAmountHook>(registry, ANTI_MAGIC_SHELL, &AntiMagicShellPool) ? 1 : 0;
    rows += RegisterScript<AbsorbHook>(registry, ANTI_MAGIC_SHELL, &AntiMagicShellAbsorbs) ? 1 : 0;
    return rows;
}

int32 DeathKnight::AntiMagicShellTakes(int32 remaining, int32 pool, int32 percent)
{
    if (remaining <= 0 || pool <= 0 || percent <= 0)
    {
        return 0;
    }
    int64_t const share = int64_t(remaining) * std::min(percent, 100) / 100;
    return int32(std::min<int64_t>(share, pool));
}