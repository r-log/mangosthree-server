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

#ifndef MANGOSSERVER_SPELLS_CLASSES_WARLOCK_HEALTHSTONE_H
#define MANGOSSERVER_SPELLS_CLASSES_WARLOCK_HEALTHSTONE_H

#include "spells/classes/warlock/Warlock.h"

/**
 * @file Healthstone.h
 * @brief Healthstone (6262, the use of the stone Create Healthstone makes) and what Soulburn adds to it: the leaves of
 * Healthstone.cpp.
 *
 * The client's text reads "Instantly restores ${($basehp(9, $pl))*.45} health. Soulburn: Increases maximum health by
 * $79437s1% for $79437d": the heal is the spell's first effect (45) percent of the base health of class 9, the warlock,
 * at the level of whoever uses the stone, and with Soulburn the user also holds 79437 (20% more maximum health for
 * 8 s). The retail 4.3.4 sniff (build 15595, 2012-05-28), packets 176481 and 127599, shows heals of 17,183 and, with
 * Glyph of Healthstone (56224, 30% more), 22,338, for a base of 38,184 at level 85. Healthstone.cpp registers, for the
 * stone's use, three rows: the effect-value row of 6262, whose value is the percent of the base health; the cast-start row of 6262,
 * which uses Soulburn up and, when the user held it, casts 79437 at him; and the aura-amount row of 79437, whose
 * amount is its percent of the target's maximum health. The glyph is the engine's own spell modifier.
 *
 * Create Healthstone (6201) has one effect, a script effect whose value is 45, and makes the stone itself: Healthstone.cpp
 * registers its dummy-effect row, which gives the warlock the Minor Healthstone (5512). The client's data holds no
 * Improved Healthstone (18692, 18693: the talent that made a stone of a higher rank), nor the other ranks of the
 * spell, so the stone is always the one.
 */

namespace Warlock
{
    /// Registers Healthstone's rows on `registry`: the effect-value and cast-start rows of 6262, the aura-amount row of
    /// 79437 and the dummy-effect row of 6201; answers 4, the rows registered.
    uint32 RegisterHealthstone(SpellHandlerRegistry& registry);

    /// The base health of class `classId` at level `level` in the client's gtOCTBaseHPByClass table, the table the
    /// player level loader reads: a level past the table's last reads the last row, level 0 the first. 0 for a class
    /// the table does not hold.
    uint32 ClassBaseHealth(uint32 classId, uint32 level);

    /// `percent` percent of `health`, the fraction cut off. 0 for a percent below 0.
    uint32 PercentOfHealth(uint32 health, int32 percent);
}

#endif
