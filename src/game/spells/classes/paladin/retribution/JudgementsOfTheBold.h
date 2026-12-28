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

#ifndef MANGOSSERVER_SPELLS_CLASSES_PALADIN_RETRIBUTION_JUDGEMENTSOFTHEBOLD_H
#define MANGOSSERVER_SPELLS_CLASSES_PALADIN_RETRIBUTION_JUDGEMENTSOFTHEBOLD_H

#include "spells/classes/paladin/Paladin.h"

/**
 * @file JudgementsOfTheBold.h
 * @brief Judgements of the Bold (89901, Retribution): the leaves of JudgementsOfTheBold.cpp.
 *
 * The talent's text reads "Your Judgement grants you 25% of your base mana over 10 sec". Judgement's cast-end row
 * calls Paladin::JudgementsOfTheBoldAfter, which casts 89906 at the paladin when he holds 89901. 89906 is a periodic
 * energize of mana at base points 25 for 10 s at 1000 ms, which would pay 25 mana a tick as it stands: the amount row
 * registered here sets each tick to a tenth of 25 percent of the paladin's base mana. A cast of 89906 while it runs
 * is the engine's re-application of a periodic aura (the due tick kept, the full duration after it), so the row does
 * nothing for a refresh.
 */

namespace Paladin
{
    /// Registers the aura-amount and tick rows of 89906 (its first effect) on `registry`; answers 2, the rows registered.
    uint32 RegisterJudgementsOfTheBold(SpellHandlerRegistry& registry);

    /// The mana one tick of Judgements of the Bold gives: `percent` of `baseMana` over `ticks` ticks, rounded to the
    /// nearest whole mana (25 percent of 23422 over 10 ticks is 585.55, 586). `ticks` of 0 gives 0, and a `percent`
    /// below 0 gives 0.
    int32 BoldTickMana(uint32 baseMana, int32 percent, uint32 ticks);

    /// The mana tick number `tick` (the first is 1) of `ticks` pays: the whole mana `percent` of `baseMana` has
    /// reached by that tick less what it had reached at the tick before (585 and 586 by turns for 25 percent of 23422
    /// over 10 ticks).
    uint32 BoldTickManaAt(uint32 baseMana, int32 percent, uint32 ticks, uint32 tick);

    /// How many ticks the aura of `durationMs` makes at `periodMs`: the whole number of periods in the duration; 0 when
    /// either is 0 or less.
    uint32 BoldTicks(int32 durationMs, uint32 periodMs);
}

#endif
