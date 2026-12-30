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

#include "spells/classes/shared/Indomitable.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitCasting.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/DamageTakenHook.h"
#include "spells/hooks/Register.h"
#include "Utilities/WorldClock.h"

namespace
{
    /// The equip spells of Indomitable Pride: the normal, Raid Finder and heroic trinket.
    uint32 const TRINKETS[] = { 108007, 109785, 109786 };
    uint32 const SHIELD = 108008;

    /// Runs before the health falls, on what the absorbs left, so a hit absorbed whole neither starts the shield nor
    /// spends the gate, and the hit that crosses the line is not cut by it. The three numbers are the trinket's own
    /// effects. His own damage, a fall or lava is no attack.
    SpellHandlerOutcome<void> ShieldOnCrossing(DamageTakenContext& ctx)
    {
        Unit& wearer = ctx.victim;
        int32 const percent = ctx.aura.Amount(EFFECT_INDEX_0);
        int32 const points = Shared::IndomitableShield(ctx.damage, ctx.aura.Amount(EFFECT_INDEX_1));
        int32 const seconds = ctx.aura.Amount(EFFECT_INDEX_2);
        if (&ctx.attacker == &wearer || percent <= 0 || points <= 0 || seconds <= 0 ||
            !ClassScripts::FallsBelow(ctx.HealthBeforeHit(), wearer.GetMaxHealth(), ctx.damage, uint32(percent)))
        {
            return SpellHandlerOutcome<void>::Continue();
        }

        ClassScripts::StartsOnceEvery(wearer.Casting().GetSpellCooldownMgr(), SHIELD, WorldClock::NowUnixMs(),
                                      uint32(seconds), [&ctx, &wearer, points]()
        {
            int32 const basePoints[MAX_EFFECT_INDEX] = { points, 0, 0 };
            ctx.CastTriggeredFrom(wearer, wearer, SHIELD, basePoints);
        });
        return SpellHandlerOutcome<void>::Continue();
    }
}

int32 Shared::IndomitableShield(uint32 damage, int32 percent)
{
    return percent > 0 ? int32(uint64(damage) * uint32(percent) / 100) : 0;
}

uint32 Shared::RegisterIndomitable(SpellHandlerRegistry& registry)
{
    return RegisterRanks<DamageTakenHook>(registry, TRINKETS, &ShieldOnCrossing);
}
