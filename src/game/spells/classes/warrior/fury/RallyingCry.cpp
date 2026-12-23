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

#include "spells/classes/warrior/fury/RallyingCry.h"
#include "entities/unit/Unit.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/DummyEffectHook.h"
#include "spells/hooks/Register.h"

namespace
{
    /// 97462 (Rallying Cry), its dummy effect on each unit the area reaches: the warrior casts the buff at the unit,
    /// triggered, with its first effect set to the unit's own share of maximum health; the effect ends.
    SpellHandlerOutcome<void> RallyingCryDummy(DummyEffectContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_0 || !ctx.target)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        int32 const health = Warrior::RallyingCryHealth(ctx.target->GetMaxHealth(), ctx.value);
        if (health <= 0)
        {
            return SpellHandlerOutcome<void>::Return();
        }
        int32 basePoints[MAX_EFFECT_INDEX] = {};
        basePoints[EFFECT_INDEX_0] = health;
        ctx.CastTriggered(*ctx.target, Warrior::RALLYING_CRY_BUFF, basePoints);
        return SpellHandlerOutcome<void>::Return();
    }

    /// 97463 (the buff), at its apply: the member's current health rises with his maximum by the aura's amount, as the
    /// retail 4.3.4 sniff reads it (a pet 114510 / 114510 -> 137412 / 137412). Only the apply is handled here: the end
    /// keeps the engine's default, which takes the maximum back and lowers the current health to the new maximum.
    SpellHandlerOutcome<void> RallyingCryBuffApplied(AuraApplyContext& ctx)
    {
        if (!ctx.real)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        int32 const amount = ctx.aura.Amount(EFFECT_INDEX_0);
        if (amount > 0)
        {
            ctx.target.ModifyHealth(amount);
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Warrior::RegisterRallyingCry(SpellHandlerRegistry& registry)
{
    return RegisterScript<DummyEffectHook>(registry, RALLYING_CRY, &RallyingCryDummy) +
           RegisterScript<AuraApplyHook>(registry, RALLYING_CRY_BUFF, &RallyingCryBuffApplied);
}

int32 Warrior::RallyingCryHealth(uint32 maxHealth, int32 percent)
{
    if (percent <= 0)
    {
        return 0;
    }
    return int32(uint64(maxHealth) * uint64(percent) / 100);
}
