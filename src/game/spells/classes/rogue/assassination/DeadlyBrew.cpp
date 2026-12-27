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

#include "spells/classes/rogue/assassination/DeadlyBrew.h"

#include "entities/unit/Unit.h"
#include "entities/unit/UnitDefines.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/hooks/Register.h"

namespace
{
    /// The poison of the item, which the talent's text names.
    constexpr uint32 CRIPPLING_POISON = 3409;

    SpellHandlerOutcome<SpellAuraProcResult> ApplyCripplingPoison(OnProcContext& ctx)
    {
        bool const cast = ctx.victim && ctx.CastTriggered(*ctx.victim, CRIPPLING_POISON);
        return SpellHandlerOutcome<SpellAuraProcResult>::Return(cast ? SPELL_AURA_PROC_OK : SPELL_AURA_PROC_FAILED);
    }
}

uint32 Rogue::RegisterDeadlyBrew(SpellHandlerRegistry& registry)
{
    uint32 rows = 0;
    for (uint32 rank : { 51625, 51626 })
    {
        rows += RegisterScript<OnProcHook>(registry, rank, &ApplyCripplingPoison) ? 1 : 0;
    }
    return rows;
}
