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

#include "spells/classes/warrior/fury/BerserkerRage.h"
#include "spells/classes/warrior/fury/EnragedRegeneration.h"
#include "entities/unit/Unit.h"
#include "spells/hooks/AfterCastHook.h"
#include "spells/hooks/CheckCastHook.h"
#include "spells/hooks/Register.h"

namespace
{
    /// 18499 (Berserker Rage), the check of the cast: refused (can't do that right now) while Enraged Regeneration
    /// heals the caster, which lets no new Enrage effect start. A refused cast starts no cooldown.
    SpellHandlerOutcome<SpellCastResult> BerserkerRageCheck(CheckCastContext& ctx)
    {
        if (Warrior::NewEnrageBlocked(ctx.caster))
        {
            return SpellHandlerOutcome<SpellCastResult>::Return(SPELL_FAILED_CANT_DO_THAT_RIGHT_NOW);
        }
        return SpellHandlerOutcome<SpellCastResult>::Continue();
    }

    /// 18499 (Berserker Rage), after the cast: the caster, when he holds Glyph of Berserker Rage, casts 23690 at
    /// himself, triggered.
    SpellHandlerOutcome<void> BerserkerRageAfterCast(AfterCastContext& ctx)
    {
        if (ctx.caster.Auras().HasAura(Warrior::GLYPH_OF_BERSERKER_RAGE))
        {
            ctx.CastTriggered(ctx.caster, Warrior::BERSERKER_RAGE_ENERGIZE);
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Warrior::RegisterBerserkerRage(SpellHandlerRegistry& registry)
{
    uint32 rows = 0;
    rows += RegisterScript<CheckCastHook>(registry, BERSERKER_RAGE, &BerserkerRageCheck) ? 1 : 0;
    rows += RegisterScript<AfterCastHook>(registry, BERSERKER_RAGE, &BerserkerRageAfterCast) ? 1 : 0;
    return rows;
}
