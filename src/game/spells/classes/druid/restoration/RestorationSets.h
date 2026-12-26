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

#ifndef MANGOSSERVER_SPELLS_CLASSES_DRUID_RESTORATION_RESTORATIONSETS_H
#define MANGOSSERVER_SPELLS_CLASSES_DRUID_RESTORATION_RESTORATIONSETS_H

#include "spells/classes/druid/Druid.h"

/**
 * @file RestorationSets.h
 * @brief The mana bonuses of the Restoration sets: what RestorationSets.cpp registers and its leaf.
 *
 * Tier 12, two pieces (99013): a Lifebloom tick can give 1% of base mana (99007, whose own effect holds 1 mana, so
 * the amount is handed to the cast). Tier 13, two pieces (105715): the cheaper healing spells (105713) come after
 * Innervate, not after the Rejuvenation the client's mask names.
 */

namespace Druid
{
    /// `percent` of `baseMana`, cut to a whole number; 0 for a percent of 0 or less.
    int32 BaseManaShare(uint32 baseMana, int32 percent);

    /// Registers the check-proc rows of the two bonuses, the on-proc row of the first and the after-cast row of
    /// Innervate on `registry`; answers 4, the rows registered.
    uint32 RegisterRestorationSets(SpellHandlerRegistry& registry);
}

#endif
