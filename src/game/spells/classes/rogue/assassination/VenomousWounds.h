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

#ifndef MANGOSSERVER_SPELLS_CLASSES_ROGUE_ASSASSINATION_VENOMOUSWOUNDS_H
#define MANGOSSERVER_SPELLS_CLASSES_ROGUE_ASSASSINATION_VENOMOUSWOUNDS_H

#include "spells/classes/rogue/Rogue.h"
#include "Utilities/ObjectGuid.h"

class Unit;

/**
 * @file VenomousWounds.h
 * @brief Venomous Wounds (79133, 79134): a tick of the rogue's own Rupture or Garrote on a target that carries a poison
 * of his may wound it and give energy; a target that dies with his Rupture on it gives energy for the time left.
 */

namespace Rogue
{
    /// Whether `target` carries a poison that `rogue` put on it: a holder of his whose spell is dispelled as poison.
    bool PoisonedBy(Unit const& target, ObjectGuid const& rogue);
    /// The energy for a Rupture that had `leftMs` to run when its target died: `perPeriod` for each full 2000 ms.
    int32 RuptureRefund(int32 leftMs, int32 perPeriod);

    /// The check-proc and on-proc rows of both ranks and the aura-remove row of Rupture; answers 5.
    uint32 RegisterVenomousWounds(SpellHandlerRegistry& registry);
}

#endif
