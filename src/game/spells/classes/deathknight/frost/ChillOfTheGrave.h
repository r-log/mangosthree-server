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

#ifndef MANGOSSERVER_SPELLS_CLASSES_DEATHKNIGHT_CHILLOFTHEGRAVE_H
#define MANGOSSERVER_SPELLS_CLASSES_DEATHKNIGHT_CHILLOFTHEGRAVE_H

#include "spells/classes/deathknight/DeathKnight.h"

/**
 * @file ChillOfTheGrave.h
 * @brief Chill of the Grave (49149, 50115): the rows of ChillOfTheGrave.cpp.
 *
 * A Chains of Ice, Howling Blast, Icy Touch or Obliterate that landed on an enemy gives the talent's runic power once,
 * whatever the number of targets (50480, which Frost Presence raises by the client's own modifier). The talent's own
 * proc never starts: it would answer Plague Strike too, and once for each target hit.
 *
 * The after-cast row of Howling Blast is also where Cinderglacier takes its one charge for the whole cast
 * (Cinderglacier.h): a spell holds one after-cast row.
 */

namespace DeathKnight
{
    /// Registers the two check-proc and four after-cast rows; answers 6, the rows registered.
    uint32 RegisterChillOfTheGrave(SpellHandlerRegistry& registry);
}

#endif
