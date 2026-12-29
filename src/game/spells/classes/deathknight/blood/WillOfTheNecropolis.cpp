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

#include "spells/classes/deathknight/blood/WillOfTheNecropolis.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitCasting.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/DamageTakenHook.h"
#include "spells/hooks/Register.h"
#include "Utilities/WorldClock.h"

#include <ctime>

namespace
{
    uint32 const WILL_OF_THE_NECROPOLIS_RANKS[] = { 52284, 81163, 81164 };
    uint32 const DAMAGE_CUT = 81162;
    uint32 const FREE_RUNE_TAP = 96171;
    uint32 const RUNE_TAP = 48982;
    /// The share of his maximum health and the time between two starts, from the talent's text; no effect holds them.
    uint32 const HEALTH_PERCENT = 30;
    uint32 const GAP_SECONDS = 45;

    /// The client's proc (any damage taken starts 81162) never runs.
    SpellHandlerOutcome<bool> NoOwnProc(CheckProcContext& /*ctx*/)
    {
        return SpellHandlerOutcome<bool>::Return(false);
    }

    /// Runs before the health falls, on what the absorbs left, so the hit that crosses is not cut. His own damage, a
    /// fall or lava does not count (assumed). The gate is 81162's cooldown, asked last: a hit that does not cross
    /// leaves it alone.
    SpellHandlerOutcome<void> StartOnCrossing(DamageTakenContext& ctx)
    {
        Unit& knight = ctx.victim;
        if (&ctx.attacker == &knight ||
            !DeathKnight::FallsBelow(ctx.HealthBeforeHit(), knight.GetMaxHealth(), ctx.damage, HEALTH_PERCENT))
        {
            return SpellHandlerOutcome<void>::Continue();
        }

        DeathKnight::StartsOnceEvery(knight.Casting().GetSpellCooldownMgr(), DAMAGE_CUT, WorldClock::NowUnixMs(), GAP_SECONDS,
                                     [&ctx, &knight]()
        {
            ctx.CastTriggeredFrom(knight, knight, FREE_RUNE_TAP);
            knight.Casting().RemoveSpellCooldown(RUNE_TAP, true);
            int32 const points[MAX_EFFECT_INDEX] = { ctx.aura.Amount(EFFECT_INDEX_0), 0, 0 };
            ctx.CastTriggeredFrom(knight, knight, DAMAGE_CUT, points);
        });
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 DeathKnight::RegisterWillOfTheNecropolis(SpellHandlerRegistry& registry)
{
    uint32 rows = RegisterRanks<CheckProcHook>(registry, WILL_OF_THE_NECROPOLIS_RANKS, &NoOwnProc);
    rows += RegisterRanks<DamageTakenHook>(registry, WILL_OF_THE_NECROPOLIS_RANKS, &StartOnCrossing);
    return rows;
}
