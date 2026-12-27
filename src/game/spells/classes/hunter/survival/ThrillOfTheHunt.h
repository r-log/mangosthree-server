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

#ifndef MANGOSSERVER_SPELLS_CLASSES_HUNTER_SURVIVAL_THRILLOFTHEHUNT_H
#define MANGOSSERVER_SPELLS_CLASSES_HUNTER_SURVIVAL_THRILLOFTHEHUNT_H

#include "spells/classes/hunter/Hunter.h"

/**
 * @file ThrillOfTheHunt.h
 * @brief Thrill of the Hunt (34497, 34498, 34499): focus back from Arcane Shot, Explosive Shot and Black Arrow.
 *
 * At the talent's chance (5 / 10 / 15), rolled once when one of the three is used, whatever its result, he gets the
 * talent's percent (40) of the shot's own base cost back (34720), also when the shot was free. The talent's
 * spell_proc_event row names the three shots and the end of the cast. ThrillOfTheHunt.cpp registers one proc row for
 * each rank.
 */

namespace Hunter
{
    /// The focus Thrill of the Hunt gives back: `percent` percent of the shot's base cost, truncated.
    int32 ThrillRefund(uint32 baseCost, int32 percent);

    /// Registers the proc rows of the three ranks on `registry`; answers 3, the rows registered.
    uint32 RegisterThrillOfTheHunt(SpellHandlerRegistry& registry);
}

#endif
