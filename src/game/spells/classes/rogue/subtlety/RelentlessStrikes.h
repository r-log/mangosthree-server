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

#ifndef MANGOSSERVER_SPELLS_CLASSES_ROGUE_SUBTLETY_RELENTLESSSTRIKES_H
#define MANGOSSERVER_SPELLS_CLASSES_ROGUE_SUBTLETY_RELENTLESSSTRIKES_H

#include "spells/classes/rogue/Rogue.h"

/**
 * @file RelentlessStrikes.h
 * @brief Relentless Strikes (14179, 58422, 58423): a finishing move that lands may give 25 energy.
 */

namespace Rogue
{
    /// Registers the on-proc row of each rank of Relentless Strikes; answers 3.
    uint32 RegisterRelentlessStrikes(SpellHandlerRegistry& registry);

    /// The chance in percent that a finisher of `points` combo points starts a talent worth `perPoint` percent a point:
    /// 0 with no points, at most 100.
    float FinisherChance(uint32 points, float perPoint);
}

#endif
