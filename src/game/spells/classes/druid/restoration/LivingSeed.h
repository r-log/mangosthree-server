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

#ifndef MANGOSSERVER_SPELLS_CLASSES_DRUID_RESTORATION_LIVINGSEED_H
#define MANGOSSERVER_SPELLS_CLASSES_DRUID_RESTORATION_LIVINGSEED_H

#include "spells/classes/druid/Druid.h"

/**
 * @file LivingSeed.h
 * @brief Living Seed (48496, 48499, 48500): what LivingSeed.cpp registers and its leaf.
 *
 * A critical direct heal plants a seed (48504) on the healed unit for the rank's percent of the whole heal, overheal
 * and absorbed part included. The next hit or damage tick on that unit spends the seed and it blooms (48503) on him,
 * the cast being the seed's druid's. The bloom's amount is the planted one: HealTables.cpp keeps every done bonus and
 * the healed unit's healing-taken percent from it, and its client data keeps it from a critical strike.
 */

namespace Druid
{
    /// `percent` of a heal of `wholeHeal`, cut to a whole number; 0 for a percent of 0 or less.
    int32 SeedAmount(uint32 wholeHeal, int32 percent);

    /// Registers the on-proc rows of the three ranks and of the seed on `registry`; answers 4, the rows registered.
    uint32 RegisterLivingSeed(SpellHandlerRegistry& registry);
}

#endif
