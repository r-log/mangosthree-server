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

#ifndef MANGOSSERVER_SPELLS_CLASSES_DRUID_ENRAGE_H
#define MANGOSSERVER_SPELLS_CLASSES_DRUID_ENRAGE_H

#include "spells/classes/druid/Druid.h"

/**
 * @file Enrage.h
 * @brief Enrage (5229): what Enrage.cpp registers.
 *
 * With four pieces of the tier 10 Feral set (70726) Enrage puts on 70725, less damage taken. That buff, and the damage
 * buff 51185 that King of the Jungle puts on an enraged bear, end with Enrage.
 */

namespace Druid
{
    /// Registers Enrage's aura rows on `registry`; answers 2, the rows registered.
    uint32 RegisterEnrage(SpellHandlerRegistry& registry);
}

#endif
