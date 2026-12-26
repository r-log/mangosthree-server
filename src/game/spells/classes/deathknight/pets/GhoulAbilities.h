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

#ifndef MANGOSSERVER_SPELLS_CLASSES_DEATHKNIGHT_GHOULABILITIES_H
#define MANGOSSERVER_SPELLS_CLASSES_DEATHKNIGHT_GHOULABILITIES_H

#include "spells/classes/deathknight/pets/Ghoul.h"

/**
 * @file GhoulAbilities.h
 * @brief The ghoul's abilities: the leaves of GhoulAbilities.cpp.
 *
 * Claw (47468), Gnaw (47481), Leap (47482) and Huddle (47484) each hold a dummy effect. The ghoul casts the second
 * spell (91776, 91800, 91809, 91838) at the dummy's target (itself for Huddle), triggered, so the energy is paid by the
 * first spell alone. A ghoul transformed by Dark Transformation casts the stronger follow-up (91778, 91797, 91802,
 * 91837) in its place.
 */

namespace DeathKnight
{
    /// Registers the four dummy rows; answers 4, the rows.
    uint32 RegisterGhoulAbilities(SpellHandlerRegistry& registry);

    /// The spell the dummy of the ability `ability` casts, the stronger one when the ghoul is `transformed`; 0 for a
    /// spell that is no ghoul ability.
    uint32 GhoulStrikeOf(uint32 ability, bool transformed);
}

#endif
