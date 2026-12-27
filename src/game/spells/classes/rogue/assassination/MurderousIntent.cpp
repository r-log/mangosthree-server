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

/**
 * @file MurderousIntent.cpp
 * @brief Murderous Intent: the energy of a Backstab on a target low in health.
 */

#include "spells/classes/rogue/assassination/MurderousIntent.h"
#include "entities/unit/Unit.h"
#include "spells/hooks/PreHitHook.h"
#include "spells/hooks/Register.h"

namespace
{
    uint32 const BACKSTAB = 53;
    uint32 const MURDEROUS_INTENT_ENERGY = 79132;

    /// Runs for a hit that landed, before its damage and after its cost was taken. The talent's first effect is the
    /// energy, its second the health percent.
    SpellHandlerOutcome<void> BackstabLands(PreHitContext& ctx)
    {
        int32 const percent = Rogue::HeldRankAmount(ctx.caster, { 14159, 14158 }, EFFECT_INDEX_1);
        if (Rogue::BelowHealth(ctx.target.GetHealth(), ctx.target.GetMaxHealth(), percent))
        {
            int32 const energy[MAX_EFFECT_INDEX] =
                { Rogue::HeldRankAmount(ctx.caster, { 14159, 14158 }, EFFECT_INDEX_0), 0, 0 };
            ctx.CastTriggered(ctx.caster, MURDEROUS_INTENT_ENERGY, energy);
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

bool Rogue::BelowHealth(uint32 health, uint32 maxHealth, int32 percent)
{
    return percent > 0 && uint64(health) * 100 < uint64(maxHealth) * uint32(percent);
}

uint32 Rogue::RegisterMurderousIntent(SpellHandlerRegistry& registry)
{
    return RegisterScript<PreHitHook>(registry, BACKSTAB, &BackstabLands) ? 1 : 0;
}
