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

#ifndef MANGOSSERVER_SPELLS_CLASSES_WARRIOR_BLOODANDTHUNDER_H
#define MANGOSSERVER_SPELLS_CLASSES_WARRIOR_BLOODANDTHUNDER_H

#include "spells/classes/warrior/Warrior.h"

/**
 * @file BloodAndThunder.h
 * @brief Blood and Thunder's spread of Rend: the leaves of BloodAndThunder.cpp.
 *
 * The 4.3.4 client's text of Blood and Thunder (84614, 84615) reads "When you Thunder Clap a target affected by your
 * Rend, you have a $s1% chance to affect every target with Rend." Its one effect is a dummy aura holding the chance (50
 * and 100). BloodAndThunder.cpp registers one row, at the after-hit hook of Thunder Clap (6343): at the first hit of a
 * cast (Warrior::FirstOfCast over the first two script words of the talent's holder, the spell and the server update)
 * the warrior looks for an enemy within Thunder Clap's radius of him that holds his Rend (94009), rolls the rank's
 * chance once through the proc seam when one does, and keeps the answer in the third word; every hit of that cast, the
 * first included, then casts his Rend at the unit it hit when the answer is yes. A cast with no Rend in reach rolls
 * nothing and spreads nothing. A Rend that Thunder Clap casts is a triggered cast: its hits are periodic, so it starts
 * no proc of Thunderstruck or Sword and Board.
 */

namespace Warrior
{
    /// Registers the after-hit row of Thunder Clap on `registry`; answers the rows registered (1).
    uint32 RegisterBloodAndThunder(SpellHandlerRegistry& registry);

    /// Blood and Thunder, ranks 1 and 2, and Thunder Clap.
    uint32 const BLOOD_AND_THUNDER_RANK_1 = 84614;
    uint32 const BLOOD_AND_THUNDER_RANK_2 = 84615;
    uint32 const THUNDER_CLAP = 6343;

    /// Whether the roll is made at a hit of Thunder Clap: at the first hit of a cast only, and only when an enemy in
    /// reach holds his Rend.
    bool BloodAndThunderRolls(bool firstHit, bool rendInReach);

    /// The answer the third word holds after a hit: at the first hit of a cast the roll's answer (`lands`, false when
    /// it was not made), at a later hit the answer the word held (`before`, 1 for yes). 0 or 1.
    int32 BloodAndThunderAnswer(bool firstHit, int32 before, bool lands);
}

#endif
