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

#ifndef MANGOSSERVER_SPELLS_CLASSES_SHAMAN_RESTORATION_CLEANSINGWATERS_H
#define MANGOSSERVER_SPELLS_CLASSES_SHAMAN_RESTORATION_CLEANSINGWATERS_H

#include "spells/classes/shaman/Shaman.h"

/**
 * @file CleansingWaters.h
 * @brief Cleansing Waters (86959, 86962): the heal a Cleanse Spirit that removed something gives its target: the
 * leaves of CleansingWaters.cpp.
 *
 * The talent's text reads "when your Cleanse Spirit successfully removes a harmful effect, you also heal the target";
 * the heal can occur once every 6 seconds. CleansingWaters.cpp registers an after-cast row on Cleanse Spirit (51886)
 * that casts the rank's heal (86961 for rank 1, 86958 for rank 2) at the target when the cast removed at least one
 * stack of anything, from either of its two dispel effects (the curse, and the Magic of Improved Cleanse Spirit). The
 * heal's own cooldown (6000 ms in the client's data) keeps the interval: a triggered cast is refused by it and starts
 * it. The heals are damage class none; SpellTables.cpp names both so that they take his spell power at their
 * coefficients (0.141 and 0.282) and his done percents, and roll a crit.
 */

namespace Shaman
{
    /// Registers Cleansing Waters' after-cast row on Cleanse Spirit (51886) on `registry`; answers 1, the rows
    /// registered.
    uint32 RegisterCleansingWaters(SpellHandlerRegistry& registry);

    /// The heal the talent rank `rankSpell` casts: 86961 for 86959 (rank 1), 86958 for 86962 (rank 2); 0 for any other
    /// spell.
    uint32 CleansingWatersHeal(uint32 rankSpell);
}

#endif
