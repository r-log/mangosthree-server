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

#ifndef MANGOSSERVER_SPELLS_CLASSES_DRUID_RESTORATION_HEALERSETS_H
#define MANGOSSERVER_SPELLS_CLASSES_DRUID_RESTORATION_HEALERSETS_H

#include "spells/classes/druid/Druid.h"

/**
 * @file HealerSets.h
 * @brief The procs of the older druid sets, idols and trinkets: what HealerSets.cpp registers and its leaf.
 *
 * Dreamwalker Raiment (28716: a Rejuvenation tick can restore mana, rage or energy; 28744: Regrowth adds maximum
 * health; 28719: a critical Healing Touch or Regrowth gives back a share of its cost), the Healing Touch refund
 * (28847), the Malorne sets' mana (37288, 37295), the tier 6 trinket (40442) and the tier 10 Restoration set's four
 * pieces (70664: a Rejuvenation tick can put 70691, which ticks for the same amount, on a unit that holds neither).
 * Which events reach each is its proc row's and its client data's: the database gives 28716 and 28744 their chance,
 * the client data holding none.
 */

namespace Druid
{
    /// `percent` of the mana a spell of `costPercent` percent of `baseMana` costs, each step cut to a whole number;
    /// 0 for a percent of 0 or less.
    int32 CostRefund(uint32 baseMana, uint32 costPercent, int32 percent);

    /// Registers the rows of the eight bonuses on `registry`: an on-proc row each, the Malorne pair's check-proc rows
    /// and the jumped Rejuvenation's target row; answers 11, the rows registered.
    uint32 RegisterHealerSets(SpellHandlerRegistry& registry);
}

#endif
