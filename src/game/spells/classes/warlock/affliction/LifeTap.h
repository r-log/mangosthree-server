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
 * the first effect's value, which in the 4.3.4 data is 1 point a level from the spell's level 5, so the tap cost 80
 * health at level 85 and gave those 80 plus half his spell power.
 *
 * The tooltip's variable of Life Tap (the client's SpellDescriptionVariables row 175, the one 1454 names) reads
 *   $tap1=$?s18182[${$1454m2+10}][${$1454m2}] $tap2=$?s18183[${$1454m2+20}][${$<tap1>}] $mana=${$<tap2>}
 * so Improved Life Tap's ranks (18182, 18183: a dummy aura on Life Tap whose first effect is 10 and 20) add their
 * amount to the second effect's 120 (130 and 140 percent of the cost): LifeTapManaPercent. Mana Feed (30326, 85175)
 * has a first effect of 30 and 60: that share of the mana the tap gave goes to his demon through the energize 32553,
 * which targets the caster's pet: ManaFeedShare. Neither talent is a spell modifier on an effect value, so the row
 * reads each from its holder, its first effect only (the 3.3.5 rule summed every modifier effect of Mana Feed, so the
 * demon got 130 and 160 percent). LifeTap.cpp registers one row, the dummy-effect row of 1454. Glyph of Life Tap (63320)
 * is a global-cooldown modifier in the client data and needs no row.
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

    /// The share of the cost a tap gives as mana, with Improved Life Tap: `manaPercent`, the second effect's value
    /// (120), with `improvedPercent`, the first effect of the Improved Life Tap rank he holds (10, 20), added to it as
    /// the tooltip's $tap1 and $tap2 do (130, 140); `manaPercent` alone for an `improvedPercent` of 0 or less (no
    /// talent).
    int32 LifeTapManaPercent(int32 manaPercent, int32 improvedPercent);

    /// The mana of a tap that gave `mana` that Mana Feed gives his demon: `percent`, the first effect of the Mana Feed
    /// rank he holds (30, 60), of it, the fraction cut off and held to INT32_MAX; 0 for a `mana` or a `percent` of 0 or
    /// less.
    int32 ManaFeedShare(int32 mana, int32 percent);

    /// Whether a warlock with `health` can pay `cost`: his health is above it, so the tap leaves him alive.
    bool LifeTapPays(uint32 health, uint32 cost);

    /// The tap itself on `warlock`, with the percent of Life Tap's third effect (15) and the share of the cost it gives
    /// as mana (the second effect's 120, or LifeTapManaPercent's with Improved Life Tap): when his health is above the
    /// cost of his maximum health (LifeTapCost, LifeTapPays) and the cost gives mana (LifeTapMana), the cost is taken
    /// from his health, with no log line, and the mana it gives is answered. Nothing is taken and 0 answered when his
    /// health does not reach the cost or the cost gives no mana.
    int32 LifeTapPay(Unit& warlock, int32 costPercent, int32 manaPercent);
}

#endif
