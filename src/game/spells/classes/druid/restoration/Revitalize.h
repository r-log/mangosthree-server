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

#ifndef MANGOSSERVER_SPELLS_CLASSES_DRUID_RESTORATION_REVITALIZE_H
#define MANGOSSERVER_SPELLS_CLASSES_DRUID_RESTORATION_REVITALIZE_H

#include "spells/classes/druid/Druid.h"

#include <initializer_list>

class Unit;

/**
 * @file Revitalize.h
 * @brief Revitalize (48539, 48544): what Revitalize.cpp registers, the heal tick test the mana procs share and the
 * Replenishment grant.
 *
 * A tick of Rejuvenation or Lifebloom can give the druid a share of his mana (the engine casts 81094 with the rank's
 * value; the talent's proc row holds the 12 s between two), and each Lifebloom cast or renewed gives his group
 * Replenishment.
 */

namespace Druid
{
    /// True when the event is a heal tick (procEx) of one of `spells`; `procSpell` is 0 for an event with no spell.
    bool TickOf(uint32 procSpell, uint32 procEx, std::initializer_list<uint32> spells);

    /// A druid who holds a rank of Revitalize casts Replenishment (57669) at himself, triggered; nothing for another.
    void GrantReplenishment(Unit& druid);

    /// Registers the check-proc rows of the two ranks and the after-cast rows of the two Lifeblooms on `registry`;
    /// answers 4, the rows registered.
    uint32 RegisterRevitalize(SpellHandlerRegistry& registry);
}

#endif
