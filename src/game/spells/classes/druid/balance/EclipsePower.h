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

#ifndef MANGOSSERVER_SPELLS_CLASSES_DRUID_BALANCE_ECLIPSEPOWER_H
#define MANGOSSERVER_SPELLS_CLASSES_DRUID_BALANCE_ECLIPSEPOWER_H

#include "Platform/Define.h"
#include "spells/classes/druid/Druid.h"

/**
 * @file EclipsePower.h
 * @brief The druid's Eclipse bar: where each Eclipse ends.
 *
 * The client's text of Eclipse (Solar) 48517 and Eclipse (Lunar) 48518: "Cancelled when Balance Energy reaches 0."
 * The Eclipse mastery driver 79577 starts them (aura 328, at 100 and at -100).
 * Its row also keeps the direction markers, pays Euphoria and forgets them on an emptied bar.
 */

namespace Druid
{
    /// Whether a bar standing at `now` ends Eclipse (Solar): it has come down to 0 or gone below.
    inline bool EndsSolarEclipse(int32 now) { return now <= 0; }

    /// Whether a bar standing at `now` ends Eclipse (Lunar): it has come up to 0 or gone above.
    inline bool EndsLunarEclipse(int32 now) { return now >= 0; }

    /// The PowerAmount row of the Eclipse mastery driver; answers 1.
    uint32 RegisterEclipsePower(SpellHandlerRegistry& registry);
}

#endif
