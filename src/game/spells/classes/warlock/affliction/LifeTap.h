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

#ifndef MANGOSSERVER_SPELLS_CLASSES_WARLOCK_LIFETAP_H
#define MANGOSSERVER_SPELLS_CLASSES_WARLOCK_LIFETAP_H

#include "spells/classes/warlock/Warlock.h"

/**
 * @file LifeTap.h
 * @brief Life Tap (1454): the leaves of LifeTap.cpp.
 *
 * The 4.3.4 client data's text of Life Tap reads "You Life Tap for $s3% of your total health, converting $<mana>% of
 * that into mana": its third effect holds the 15 and its second the 120, and its first is the dummy effect that does
 * the tap. The warlock pays that share of his maximum health, taken with no combat log line, and the energize spell
 * 31818 gives him mana for the stated share of what he paid. The 3.3.5 rule the engine ran before took the cost from
 * the first effect's value, which is 0 in the 4.3.4 data, so the tap cost no health, and gave half his spell power.
 * LifeTap.cpp registers one row, the dummy-effect row of 1454: Improved Life Tap and Mana Feed, which the 3.3.5 rule
 * applied by their icons, are read from the tap by the spec waves that hold them. Glyph of Life Tap (63320) is a
 * global-cooldown modifier in the client data and needs no row.
 */

namespace Warlock
{
    /// Registers Life Tap's row on `registry`: the dummy-effect row of 1454; answers 1, the rows registered.
    uint32 RegisterLifeTap(SpellHandlerRegistry& registry);

    /// The health a tap of a warlock whose maximum health is `maxHealth` costs: `percent`, the third effect's value, of
    /// it, the fraction cut off; 0 for a percent of 0 or less.
    uint32 LifeTapCost(uint32 maxHealth, int32 percent);

    /// The mana a tap that cost `cost` gives: `percent`, the second effect's value, of the cost, the fraction cut off;
    /// 0 for a percent of 0 or less.
    int32 LifeTapMana(uint32 cost, int32 percent);

    /// Whether a warlock with `health` can pay `cost`: his health is above it, so the tap leaves him alive.
    bool LifeTapPays(uint32 health, uint32 cost);

    /// The tap itself on `warlock`, with the percents of Life Tap's third and second effects (15 and 120): when his
    /// health is above the cost of his maximum health (LifeTapCost, LifeTapPays) and the cost gives mana
    /// (LifeTapMana), the cost is taken from his health, with no log line, and the mana it gives is answered. Nothing
    /// is taken and 0 answered when his health does not reach the cost or the cost gives no mana.
    int32 LifeTapPay(Unit& warlock, int32 costPercent, int32 manaPercent);
}

#endif
