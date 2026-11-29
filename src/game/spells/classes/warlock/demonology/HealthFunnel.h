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

/**
 * @file HealthFunnel.h
 * @brief Health Funnel (755): the leaves of HealthFunnel.cpp.
 *
 * The 4.3.4 client data's text of Health Funnel reads "Sacrifices $s3% of your total health to restore $s1% of your
 * summoned Demon's total health every $t1 sec": its first effect is the periodic heal of the demon (6 percent of its
 * maximum health, every second) and its third effect holds the 1 of the warlock's cost. The 3.3.5 rule the engine ran
 * took the cost from the spell's power per second, which is 0 in the 4.3.4 data, so the funnel cost him nothing.
 * HealthFunnel.cpp registers one row, the periodic-tick row of 755, which runs on the demon's aura with the warlock as
 * its caster: at each tick of the heal the warlock pays that share of his maximum health, taken with no combat log
 * line; a tick that costs all the health he has left kills him, and heals nothing (the only word from the 4.3.4 years
 * is that the spell can kill its caster). He pays at a full-health demon too, as the text reads.
 * The cost reads the effect's own value: Improved Health Funnel (18703, 18704: a cost modifier of -10/-20 percent on
 * the funnel's mask) is not taken yet; the Demonology wave wires it. The heal is the engine's.
 */

namespace Warlock
{
    /// Registers Health Funnel's row on `registry`: the periodic-tick row of 755; answers 1, the rows registered.
    uint32 RegisterHealthFunnel(SpellHandlerRegistry& registry);

    /// The health a tick costs a warlock who has `health` of `maxHealth`: `percent`, the third effect's value, of the
    /// maximum, the fraction cut off, held to the health he has; a cost equal to his health is the one that kills him.
    /// 0 for a percent of 0 or less.
    uint32 HealthFunnelCost(uint32 health, uint32 maxHealth, int32 percent);

    /// The tick on `warlock`, with the percent of Health Funnel's third effect (1) and the funnel's row `spell`: the
    /// cost HealthFunnelCost reckons from his health and maximum health is taken from his health, with no log line;
    /// a cost of all his health is dealt to him as self-damage with the funnel's log line, which kills him. Answers the
    /// health taken.
    uint32 HealthFunnelPay(Unit& warlock, SpellEntry const& spell, int32 percent);
}

#endif
