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

#include "spells/classes/deathknight/unholy/DeathsAdvance.h"
#include "spells/RuneService.h"
#include "data/dbc/DBCStructure.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/PeriodicTickHook.h"
#include "spells/hooks/Register.h"

namespace
{
    SpellHandlerOutcome<bool> BothUnholyRunesSpent(CheckProcContext& ctx)
    {
        // The floor's own cast ends as every cast does, and must not ask for the floor again; a floor he already
        // holds is renewed by its tick, not put on anew.
        if ((ctx.procSpell && ctx.procSpell->ID == DeathKnight::DEATHS_ADVANCE_FLOOR) ||
            ctx.owner.Auras().HasAura(DeathKnight::DEATHS_ADVANCE_FLOOR))
        {
            return SpellHandlerOutcome<bool>::Return(false);
        }
        return SpellHandlerOutcome<bool>::Return(Runes::PlacesOnCooldown(ctx.owner, RUNE_UNHOLY));
    }

    /// The floor's dummy tick: it lasts while both places are still on cooldown, and goes otherwise.
    SpellHandlerOutcome<void> FloorTick(PeriodicTickContext& ctx)
    {
        if (Runes::PlacesOnCooldown(ctx.target, RUNE_UNHOLY))
        {
            ctx.aura.ResetDuration();
        }
        else
        {
            ctx.aura.Remove(AURA_REMOVE_BY_DEFAULT);        // nothing of the holder is touched after this
        }
        return SpellHandlerOutcome<void>::Return();
    }
}

uint32 DeathKnight::RegisterDeathsAdvance(SpellHandlerRegistry& registry)
{
    uint32 rows = RegisterScript<CheckProcHook>(registry, DEATHS_ADVANCE_RANK_1, &BothUnholyRunesSpent) ? 1 : 0;
    rows += RegisterScript<CheckProcHook>(registry, DEATHS_ADVANCE_RANK_2, &BothUnholyRunesSpent) ? 1 : 0;
    rows += RegisterScript<PeriodicTickHook>(registry, DEATHS_ADVANCE_FLOOR, &FloorTick) ? 1 : 0;
    return rows;
}
