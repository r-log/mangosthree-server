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
 * @file AspectDaze.cpp
 * @brief No damage, no daze: the aspects' daze (15571) takes a hit that left damage, a swing or a spell; a hit the
 * absorbs took whole, and a spell that deals none, leave the hunter and his raid running.
 */

#include "spells/classes/hunter/beast_mastery/AspectDaze.h"
#include "spells/classes/hunter/Hunter.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/Register.h"

namespace
{
    uint32 const ASPECTS[] = { 5118, 13159 };

    /// Refuses the proc of a hit that left no damage; any other hit goes on to the engine's own checks.
    SpellHandlerOutcome<bool> NeedsDamage(CheckProcContext& ctx)
    {
        return ctx.damage ? SpellHandlerOutcome<bool>::Continue() : SpellHandlerOutcome<bool>::Return(false);
    }
}

uint32 Hunter::RegisterAspectDaze(SpellHandlerRegistry& registry)
{
    return RegisterRanks<CheckProcHook>(registry, ASPECTS, &NeedsDamage);
}
