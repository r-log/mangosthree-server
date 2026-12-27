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

#include "spells/classes/rogue/assassination/VilePoisons.h"

#include "combat/WeaponPoison.h"
#include "entities/unit/Unit.h"
#include "spells/hooks/AfterHitHook.h"
#include "spells/hooks/Register.h"

namespace
{
    constexpr uint32 FAN_OF_KNIVES = 51723;

    /// Once for each target, when its knife lands.
    SpellHandlerOutcome<void> PoisonTheTarget(AfterHitContext& ctx)
    {
        int32 const percent = Rogue::HeldRankAmount(ctx.caster, { 16515, 16514, 16513 }, EFFECT_INDEX_2);
        for (WeaponAttackType hand : { BASE_ATTACK, OFF_ATTACK })
        {
            // the first hand's poison may kill
            if (percent > 0 && ctx.target.IsAlive())
            {
                Combat::RollWeaponPoison(ctx.caster, ctx.target, hand, Rogue::PoisonShare(percent));
            }
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

float Rogue::PoisonShare(int32 percent)
{
    return percent / 100.0f;
}

uint32 Rogue::RegisterVilePoisons(SpellHandlerRegistry& registry)
{
    return RegisterScript<AfterHitHook>(registry, FAN_OF_KNIVES, &PoisonTheTarget) ? 1 : 0;
}
