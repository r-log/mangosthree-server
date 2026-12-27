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
 * @file GlyphOfBlind.cpp
 * @brief Glyph of Blind: Blind takes every damage over time effect off its target, so that it holds.
 */

#include "spells/classes/rogue/subtlety/GlyphOfBlind.h"
#include "spells/classes/shared/DamageOverTime.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/Register.h"

namespace
{
    uint32 const BLIND = 2094;
    uint32 const GLYPH_OF_BLIND = 91299;

    /// Whoever cast them. Blind deals no damage, so this is at its aura and not at its hit; nothing at the call before
    /// the add, or when a saved aura is loaded.
    SpellHandlerOutcome<void> BlindApply(AuraApplyContext& ctx)
    {
        if (ctx.real && !ctx.target.IsLoading() && ctx.caster && ctx.caster->Auras().HasAura(GLYPH_OF_BLIND))
        {
            for (AuraType type : Shared::DAMAGE_OVER_TIME_AURA_TYPES)
            {
                ctx.target.Auras().RemoveSpellsCausingAura(type);
            }
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Rogue::RegisterGlyphOfBlind(SpellHandlerRegistry& registry)
{
    return RegisterScript<AuraApplyHook>(registry, BLIND, &BlindApply) ? 1 : 0;
}
