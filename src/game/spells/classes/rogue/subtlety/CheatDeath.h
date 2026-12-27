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

#ifndef MANGOSSERVER_SPELLS_CLASSES_ROGUE_CHEATDEATH_H
#define MANGOSSERVER_SPELLS_CLASSES_ROGUE_CHEATDEATH_H

#include "spells/classes/rogue/Rogue.h"

/**
 * @file CheatDeath.h
 * @brief Cheat Death's follow-up (31231): what CheatDeath.cpp registers.
 *
 * The death-prevention rows of the talent (DamageTables.cpp) cast 31231 on the rogue who is saved; its dummy effect
 * casts Cheating Death (45182) on him.
 */

namespace Rogue
{
    /// Registers the dummy effect of 31231 on `registry`; answers the rows registered, 1.
    uint32 RegisterCheatDeath(SpellHandlerRegistry& registry);
}

#endif
