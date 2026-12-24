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

#include "spells/classes/deathknight/ItemSpells.h"
#include "entities/unit/Unit.h"
#include "spells/RuneService.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/Register.h"

namespace
{
    /// 70656 follows its text, "whenever all your runes are on cooldown": any ability the client's proc flags let
    /// through gives Advantage while no rune is ready. The answer is final, so the effect's class mask, which lacks
    /// Obliterate and others, is not asked. Which abilities trigger it in retail is an inference from that text.
    SpellHandlerOutcome<bool> AllRunesSpentCheckProc(CheckProcContext& ctx)
    {
        return SpellHandlerOutcome<bool>::Return(ctx.procSpell && Runes::AllOnCooldown(ctx.owner));
    }
}

uint32 DeathKnight::RegisterItemSpells(SpellHandlerRegistry& registry)
{
    return RegisterScript<CheckProcHook>(registry, TIER_10_MELEE_4P, &AllRunesSpentCheckProc) ? 1 : 0;
}
