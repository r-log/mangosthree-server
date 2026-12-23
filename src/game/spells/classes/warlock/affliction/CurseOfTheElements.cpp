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

#include "spells/classes/warlock/affliction/CurseOfTheElements.h"
#include "entities/unit/Unit.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/Register.h"

namespace
{
    /// Curse of the Elements.
    uint32 const ELEMENTS[] = { 1490 };

    /// The whole duration of Curse of the Elements on a player or on a player's pet, in milliseconds: 120,000, the
    /// retail 4.3.4 sniff's (build 15595, 2012-05-28).
    int32 const PLAYER_MS = 120000;

    /// 1490: Curse of the Elements, once its holder is added to a unit (`real`): when a player (or a unit a player owns or
    /// charms) cast it on a player or on a player's pet, it is cut to PLAYER_MS of time left and of whole duration
    /// (Warlock::CurseOfTheElementsCut), a player against a player as every sniffed duration is; with any other pairing (a
    /// creature's curse, or a caster that is not found) it keeps the spell's time. Nothing at the call before the add.
    SpellHandlerOutcome<void> ElementsApplied(AuraApplyContext& ctx)
    {
        if (ctx.real && ctx.caster && ctx.caster->isCharmedOwnedByPlayerOrPlayer() &&
            ctx.target.isCharmedOwnedByPlayerOrPlayer())
        {
            ctx.aura.Shorten(Warlock::CurseOfTheElementsCut(ctx.aura.Duration()));
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Warlock::RegisterCurseOfTheElements(SpellHandlerRegistry& registry)
{
    return RegisterRanks<AuraApplyHook>(registry, ELEMENTS, &ElementsApplied);
}

int32 Warlock::CurseOfTheElementsPlayerMs()
{
    return PLAYER_MS;
}

int32 Warlock::CurseOfTheElementsCut(int32 left)
{
    return left > PLAYER_MS ? left - PLAYER_MS : 0;
}
