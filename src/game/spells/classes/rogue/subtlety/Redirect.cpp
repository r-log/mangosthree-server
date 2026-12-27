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

#include "spells/classes/rogue/subtlety/Redirect.h"
#include "spells/SpellScriptQueries.h"
#include "spells/hooks/CheckCastHook.h"
#include "spells/hooks/EffectValueHook.h"
#include "spells/hooks/Register.h"

namespace
{
    uint32 const REDIRECT = 73981;

    SpellHandlerOutcome<SpellCastResult> RedirectCheck(CheckCastContext& ctx)
    {
        if (!Spells::ComboPointsOf(ctx.caster))
        {
            return SpellHandlerOutcome<SpellCastResult>::Return(SPELL_FAILED_NO_COMBO_POINTS);
        }
        if (ctx.target && Spells::ComboPointsOn(ctx.caster, *ctx.target))
        {
            return SpellHandlerOutcome<SpellCastResult>::Return(SPELL_FAILED_BAD_TARGETS);
        }
        return SpellHandlerOutcome<SpellCastResult>::Continue();
    }

    /// The effect adds the points the rogue holds to the target: the first point on a new target drops the old one, so
    /// the whole stock moves. Clearing first would leave nothing to count.
    SpellHandlerOutcome<void> RedirectPoints(EffectValueContext& ctx)
    {
        if (ctx.effIndex == EFFECT_INDEX_0)
        {
            ctx.value = int32(Spells::ComboPointsOf(ctx.caster));
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Rogue::RegisterRedirect(SpellHandlerRegistry& registry)
{
    uint32 rows = RegisterScript<CheckCastHook>(registry, REDIRECT, &RedirectCheck) ? 1 : 0;
    rows += RegisterScript<EffectValueHook>(registry, REDIRECT, &RedirectPoints) ? 1 : 0;
    return rows;
}
