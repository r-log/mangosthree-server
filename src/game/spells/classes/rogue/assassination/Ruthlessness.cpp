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

#include "spells/classes/rogue/assassination/Ruthlessness.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/hooks/Register.h"

namespace
{
    uint32 const RUTHLESSNESS_RANKS[] = { 14156, 14160, 14161 };
    uint32 const RUTHLESSNESS_POINT = 14157;

    /// The point comes after the finisher has spent its own. Which finishers start it is the proc's own data.
    SpellHandlerOutcome<SpellAuraProcResult> RuthlessnessProc(OnProcContext& ctx)
    {
        typedef SpellHandlerOutcome<SpellAuraProcResult> Outcome;
        if (!ctx.victim)
        {
            return Outcome::Return(SPELL_AURA_PROC_FAILED);
        }
        ctx.CastAfterFinish(*ctx.victim, RUTHLESSNESS_POINT);
        return Outcome::Return(SPELL_AURA_PROC_OK);
    }
}

uint32 Rogue::RegisterRuthlessness(SpellHandlerRegistry& registry)
{
    return RegisterRanks<OnProcHook>(registry, RUTHLESSNESS_RANKS, &RuthlessnessProc);
}
