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
 * @file Rogue.h
 * @brief The rogue's script rows: the list of the folder's mechanic files and their registration.
 *
 * Rogue.cpp holds RegisterRogueScripts and the list of the folder's mechanic files. Every other .cpp under
 * spells/classes/rogue defines Rogue::Register<Mechanic> (the file's name), and RegisterRogueScripts calls each of
 * them, so a new mechanic file is registered without a line here.
 */

#ifndef MANGOSSERVER_SPELLS_CLASSES_ROGUE_HONORAMONGTHIEVES_H
#define MANGOSSERVER_SPELLS_CLASSES_ROGUE_HONORAMONGTHIEVES_H

#include "spells/classes/rogue/Rogue.h"

/**
 * @file HonorAmongThieves.h
 * @brief Honor Among Thieves (51698, 51700, 51701): what HonorAmongThieves.cpp registers, and its two rules.
 *
 * A critical strike of an ability, a spell, a heal or a tick by anybody in the party or raid, the rogue included, gives
 * the rogue a combo point (51699), at most one each 4, 3 or 2 seconds, on the enemy he has selected, else on the one
 * that holds his points. White swings and pets give none.
 */

namespace Rogue
{
    /// The milliseconds between two points: 4000 and the (negative) cut of the rank's third effect; never below 0.
    uint32 HonorGapMs(int32 cut);

    enum class HonorTarget { None, Selection, PointHolder };

    /// Whom the point goes to: the selected unit when it can be struck, else the unit that holds his points when that
    /// can.
    HonorTarget HonorPointGoesTo(bool selectionCanBeStruck, bool holderCanBeStruck);

    /// Registers the three ranks' proc rows on `registry`; answers 3, the rows registered.
    uint32 RegisterHonorAmongThieves(SpellHandlerRegistry& registry);
}

#endif
