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

#ifndef MANGOSSERVER_SPELLS_CLASSES_WARLOCK_HEALTHFUNNEL_H
#define MANGOSSERVER_SPELLS_CLASSES_WARLOCK_HEALTHFUNNEL_H

#include "spells/classes/warlock/Warlock.h"

struct SpellEntry;

/**
 * @file HealthFunnel.h
 * @brief Health Funnel (755): the leaves of HealthFunnel.cpp.
 *
 * The 4.3.4 client data's text of Health Funnel reads "Sacrifices $s3% of your total health to restore $s1% of your
 * summoned Demon's total health every $t1 sec": its first effect is the periodic heal of the demon (6 percent of its
 * maximum health, every second) and its third effect holds the 1 of the warlock's cost. The 3.3.5 rule the engine ran
 * took the cost from the spell's power per second, which is 0 in the 4.3.4 data, so the funnel cost him nothing.
 * HealthFunnel.cpp registers three rows on 755; its periodic-tick row runs on the demon's aura with the warlock as
 * its caster: at each tick of the heal the warlock pays that share of his maximum health, taken with no combat log
 * line; a tick that costs all the health he has left kills him, and heals nothing (the only word from the 4.3.4 years
 * is that the spell can kill its caster). He pays at a full-health demon too, as the text reads.
 * The cost reads the effect's own value, cut by Improved Health Funnel (18703, 18704): the talent's second effect is a
 * cost modifier of -10/-20 percent on the funnel's mask, which the engine applies to a power cost and the funnel has
 * none, so the row reads the amount of the talent's aura itself and the cost is the third effect's share of his maximum
 * health times 100 plus that amount, over 100 (0.9 or 0.8 percent of his maximum health). The talent's first effect (+10/+20
 * percent on the funnel's effects) is the engine's. The talent's text also reads "your summoned demon takes 15% / 30%
 * less damage while under the effect of your Health Funnel": two more rows give it. When the funnel's aura lands on the
 * demon (the holder of its first effect, whose target is not the warlock; the second effect's holder is the warlock's
 * own), the demon casts 60955 (rank 1) or 60956 (rank 2) at itself, triggered, for the warlock as the aura's caster and
 * with the funnel as the spell that triggered it (the stacking rule of equal icons, which the funnel and the damage cut
 * share, leaves an aura alone that the other triggered); 60955 and 60956 have no duration, so the removal of the demon's
 * holder, however it ends (the cancel, the interrupt, the expiry, the demon's death), takes both off the demon with it.
 * The damage cut is never saved with the demon, its caster being the warlock and not the demon: a logout or a
 * temporary unsummon saves the demon without it and the cut goes with the unit; another demon summoned removes all
 * the old one's auras, the cut with them. The heal is the engine's.
 */

namespace Warlock
{
    /// Registers Health Funnel's rows on `registry`: the periodic-tick row, the aura-apply row and the aura-remove row of
    /// 755; answers 3, the rows registered.
    uint32 RegisterHealthFunnel(SpellHandlerRegistry& registry);

    /// The health a tick costs a warlock who has `health` of `maxHealth`: `percent`, the third effect's value, of the
    /// maximum, changed by `costModPercent` (Improved Health Funnel's -10 or -20, or 0 for no talent) as `percent` times
    /// (100 plus `costModPercent`) over 100, the fraction cut off, held to the health he has; a cost equal to his health
    /// is the one that kills him. 0 for a percent of 0 or less and for a modifier of -100 or less.
    uint32 HealthFunnelCost(uint32 health, uint32 maxHealth, int32 percent, int32 costModPercent);

    /// The tick on `warlock`, with the percent of Health Funnel's third effect (1), the cost modifier of his Improved
    /// Health Funnel (-10, -20, or 0) and the funnel's row `spell`: the cost HealthFunnelCost reckons from his health and
    /// maximum health is taken from his health, with no log line; a cost of all his health is dealt to him as self-damage
    /// with the funnel's log line, which kills him. Answers the health taken.
    uint32 HealthFunnelPay(Unit& warlock, SpellEntry const& spell, int32 percent, int32 costModPercent);

    /// The aura that cuts the damage a warlock's demon takes while he funnels it: 60956 for a warlock who holds the
    /// second rank of Improved Health Funnel (`rank2`, 18704: -30 percent), else 60955 for one who holds the first
    /// (`rank1`, 18703: -15 percent), else 0.
    uint32 ImprovedHealthFunnelAura(bool rank1, bool rank2);
}

#endif
