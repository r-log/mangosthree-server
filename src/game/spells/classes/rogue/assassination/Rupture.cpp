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

#include "spells/classes/rogue/assassination/Rupture.h"
#include "entities/unit/Unit.h"
#include "spells/SpellScriptQueries.h"
#include "spells/hooks/AuraAmountHook.h"
#include "spells/hooks/Register.h"

#include <algorithm>

namespace
{
    uint32 const RUPTURE = 1943;

    /// The share of attack power in a tick, by combo points: only the spell's text holds it.
    float const RUPTURE_ATTACK_POWER_SHARE[] = { 0.0f, 0.015f, 0.024f, 0.03f, 0.03428571f, 0.0375f };

    /// The tick is made here, before the cast's finish clears the points: attack power and points are those of the
    /// application.
    SpellHandlerOutcome<void> RuptureAmount(AuraAmountContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_0 || !ctx.caster || ctx.caster->GetTypeId() != TYPEID_PLAYER)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        float const share = Rogue::RuptureAttackPowerShare(Spells::ComboPointsOf(*ctx.caster));
        ctx.amount += int32(ctx.caster->GetTotalAttackPowerValue(BASE_ATTACK) * share + 0.5f);
        return SpellHandlerOutcome<void>::Continue();
    }
}

float Rogue::RuptureAttackPowerShare(uint32 comboPoints)
{
    return RUPTURE_ATTACK_POWER_SHARE[std::min(comboPoints, uint32(5))];
}

uint32 Rogue::RegisterRupture(SpellHandlerRegistry& registry)
{
    return RegisterScript<AuraAmountHook>(registry, RUPTURE, &RuptureAmount) ? 1 : 0;
}
