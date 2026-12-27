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

#ifndef MANGOSSERVER_SPELLS_CLASSES_HUNTER_PETS_GROWL_H
#define MANGOSSERVER_SPELLS_CLASSES_HUNTER_PETS_GROWL_H

#include "spells/classes/hunter/Hunter.h"

/**
 * @file Growl.h
 * @brief Growl (2649): Guard Dog (53178, 53179) and Silverback (62764, 62765), the row of Growl.cpp.
 *
 * Guard Dog raises Growl's threat by its rank's percent. Silverback heals the pet by its rank's percent of its health
 * (62800, 62801) when Growl hits.
 */

namespace Hunter
{
    /// Growl's threat of `value` with `percent` more of Guard Dog.
    int32 GrowlThreat(int32 value, int32 percent);

    /// Registers Growl's effect-value row on `registry`; answers 1, the rows registered.
    uint32 RegisterGrowl(SpellHandlerRegistry& registry);
}

#endif
