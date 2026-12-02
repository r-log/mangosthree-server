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

#include "spells/classes/warlock/ItemSpells.h"
#include "entities/Unit.h"

namespace
{
    /// Cheat Death: the proc effect of an item.
    uint32 const CHEAT_DEATH[] = { 28845 };

    /// 28845: the check-proc row: only the hit that takes its holder from at or above a fifth of his maximum health to
    /// below it (Warlock::CheatDeathTakes, read with his health when the event is made) goes on to the engine's own rules,
    /// which cast the healing aura; every other event is refused for the holder.
    SpellHandlerOutcome<bool> CheatDeathCheck(CheckProcContext& ctx)
    {
        bool const takes = Warlock::CheatDeathTakes(ctx.owner.GetHealth(), ctx.owner.GetMaxHealth(), ctx.damage);
        return takes ? SpellHandlerOutcome<bool>::Continue() : SpellHandlerOutcome<bool>::Return(false);
    }
}

uint32 Warlock::RegisterItemSpells(SpellHandlerRegistry& registry)
{
    return RegisterRanks<CheckProcHook>(registry, CHEAT_DEATH, &CheatDeathCheck);
}

bool Warlock::CheatDeathTakes(uint32 health, uint32 maxHealth, uint32 damage)
{
    int64 const fifth = int64(maxHealth) / 5;
    return int64(health) >= fifth && int64(health) - int64(damage) < fifth;
}
