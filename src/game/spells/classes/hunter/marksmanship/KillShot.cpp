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
 * @file KillShot.cpp
 * @brief Glyph of Kill Shot. Kill Shot's own damage is the weapon damage effect with its spell_bonus_data row.
 */

#include "spells/classes/hunter/marksmanship/KillShot.h"
#include "spells/classes/hunter/Hunter.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "entities/unit/UnitCasting.h"
#include "spells/hooks/AfterHitHook.h"
#include "spells/hooks/Register.h"

namespace
{
    uint32 const KILL_SHOT = 53351;
    uint32 const GLYPH_OF_KILL_SHOT = 63067;
    uint32 const GLYPH_COOLDOWN = 90967;

    /// A Kill Shot that hit and left its target low is ready again, once while 90967 lasts. A shot that lands after its
    /// hunter died resets nothing: the dead hold no 90967.
    SpellHandlerOutcome<void> GlyphOfKillShot(AfterHitContext& ctx)
    {
        if (ctx.caster.IsAlive() && ctx.target.IsAlive() && Hunter::HeldRank(ctx.caster, { GLYPH_OF_KILL_SHOT }) &&
            !ctx.caster.Auras().HasAura(GLYPH_COOLDOWN) &&
            Hunter::KillShotIsReset(ctx.target.GetHealth(), ctx.target.GetMaxHealth(),
                                    Hunter::HeldRankAmount(ctx.caster, { GLYPH_OF_KILL_SHOT }, EFFECT_INDEX_0)))
        {
            ctx.CastTriggered(ctx.caster, GLYPH_COOLDOWN);
            ctx.caster.Casting().RemoveSpellCooldown(KILL_SHOT, true);
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

bool Hunter::KillShotIsReset(uint64 health, uint64 maxHealth, int32 percent)
{
    return health > 0 && percent > 0 && health * 100 <= maxHealth * uint64(percent);
}

uint32 Hunter::RegisterKillShot(SpellHandlerRegistry& registry)
{
    return RegisterScript<AfterHitHook>(registry, KILL_SHOT, &GlyphOfKillShot) ? 1 : 0;
}
