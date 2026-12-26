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

#ifndef MANGOSSERVER_SPELLS_CLASSES_DRUID_FERAL_FORMITEMS_H
#define MANGOSSERVER_SPELLS_CLASSES_DRUID_FERAL_FORMITEMS_H

#include "data/dbc/SharedDefines.h"
#include "spells/classes/druid/Druid.h"

/**
 * @file FormItems.h
 * @brief The druid's item effects that answer by the form he is in: the Druid Forms Trinket (37336) and the tier 9
 * Feral relic (67353).
 */

namespace Druid
{
    /// What 37336 casts in `form`: 37344 in caster form, 37341 in Cat, 37340 in Bear, 37342 in Tree of Life, 37343 in
    /// Moonkin Form; 0 in any other.
    uint32 FormTrinketAnswer(ShapeshiftForm form);

    /// What 67353 casts in `form`: 67355 in Cat and 67354 in Bear Form; 0 in any other.
    uint32 FormRelicAnswer(ShapeshiftForm form);

    /// The OnProc rows of the two item spells; answers 2.
    uint32 RegisterFormItems(SpellHandlerRegistry& registry);
}

#endif
