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

#include "spells/classes/shaman/enhancement/FrozenPower.h"
#include "spells/data/SpellMgr.h"
#include "entities/unit/Unit.h"
#include "data/dbc/DBCStores.h"
#include "Utilities/Util.h"
#include "spells/hooks/AfterHitHook.h"
#include "spells/hooks/Register.h"
#include "entities/unit/UnitAuras.h"

namespace
{
    /// Frost Shock: the shock the talent's root rides on.
    uint32 const FROST_SHOCK = 8056;
    /// Frozen Power, ranks 1 and 2: effect 1 holds the percent chance of the root.
    uint32 const FROZEN_POWER_RANK_ONE = 63373;
    uint32 const FROZEN_POWER_RANK_TWO = 63374;
    /// Freeze: the root; its effect 0 holds the distance (in yards) the shock must be used from.
    uint32 const FREEZE = 63685;

    /// The distance in yards Freeze's effect 0 names; 0 when the spell is not in the client's data.
    int32 MinimumYards()
    {
        SpellEntry const* spell = sSpellStore.LookupEntry(FREEZE);
        return spell ? spell->CalculateSimpleValue(EFFECT_INDEX_0) : 0;
    }

    /// The percent chance rank 1 holds in its effect 1; 0 when the spell is not in the client's data.
    int32 RankOnePercent()
    {
        SpellEntry const* spell = sSpellStore.LookupEntry(FROZEN_POWER_RANK_ONE);
        return spell ? spell->CalculateSimpleValue(EFFECT_INDEX_1) : 0;
    }

    /// 8056: for a shock that struck a living target from afar, Freeze is cast at it on the held rank's chance.
    SpellHandlerOutcome<void> FrostShockHit(AfterHitContext& ctx)
    {
        if (ctx.heal || !ctx.target.IsAlive())
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        bool const rankTwo = ctx.caster.Auras().HasAura(FROZEN_POWER_RANK_TWO);
        bool const rankOne = ctx.caster.Auras().HasAura(FROZEN_POWER_RANK_ONE);
        if (!rankOne && !rankTwo)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        float const distance = ctx.caster.Where().DistanceTo(ctx.target.Where());
        int32 const minYards = MinimumYards();
        // only rank 1 without rank 2 rolls, and only from afar: no other shock draws from the random stream
        bool const rolls = rankOne && !rankTwo && distance >= float(minYards);
        int32 const roll = rolls ? irand(0, 99) : 0;
        if (Shaman::FrozenPowerRoots(distance, minYards, rankOne, rankTwo, roll, RankOnePercent()))
        {
            ctx.CastTriggered(ctx.target, FREEZE);
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Shaman::RegisterFrozenPower(SpellHandlerRegistry& registry)
{
    return RegisterScript<AfterHitHook>(registry, FROST_SHOCK, &FrostShockHit) ? 1 : 0;
}

bool Shaman::FrozenPowerRoots(float distance, int32 minYards, bool rankOne, bool rankTwo, int32 roll,
                              int32 rankOnePercent)
{
    if (distance < float(minYards))
    {
        return false;
    }
    if (rankTwo)
    {
        return true;
    }
    return rankOne && roll < rankOnePercent;
}
