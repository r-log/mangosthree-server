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

#ifndef MANGOSSERVER_SPELLS_CLASSES_WARLOCK_UNSTABLEAFFLICTION_H
#define MANGOSSERVER_SPELLS_CLASSES_WARLOCK_UNSTABLEAFFLICTION_H

#include "spells/classes/warlock/Warlock.h"

/**
 * @file UnstableAffliction.h
 * @brief Unstable Affliction's backlash (30108, 31117): the leaves of UnstableAffliction.cpp.
 *
 * The client's text reads "if the Unstable Affliction is dispelled it will cause $*9;s2 damage to the dispeller and
 * silence them for $31117d": nine times the periodic effect's value (223 at level 85 with no spell power), and a
 * silence of 4 s (31117's second effect, which the spell keeps). The 4.1.0 notes double that damage and say the
 * backlash benefits from Shadow Mastery and can no longer be critical, and a post of 2011-05-04 says the spell power
 * still counts, at about half its size after 4.1, which is the coefficient 0.2 of the periodic effect's second row
 * (30108, effect 1), against 0.4 afterwards. The whole backlash is
 *
 *     2 x 9 x (the periodic effect's value) + 9 x 0.2 x (the warlock's spell power)
 *
 * which is 4,014 + 1.8 x his spell power at level 85, and the cast takes his Shadow Mastery on top, as every Shadow
 * spell he casts does. No spell was dispelled in the retail 4.3.4 sniff (build 15595, 2012-05-28), so the figure rests
 * on the client's text, the notes and the post.
 *
 * UnstableAffliction.cpp registers three rows. The aura-apply row of 30108 keeps the whole backlash in the script
 * word of the holder's periodic effect (Warlock::UnstableAfflictionBacklash of the value the effect has at the
 * warlock's level and his spell power, both read as the aura is applied, as a damage over time takes its caster's
 * numbers). The aura-remove row of 30108 casts the backlash (31117) with that word as its damage when a dispel took the
 * holder. The crit-chance row of 31117 holds its crit chance at 0. The cast is the aura's caster's, so his done side
 * applies to it once, and the spell has no coefficient of its own to add his spell power again (the client's data and
 * the world database hold none).
 */

namespace Warlock
{
    /// Registers Unstable Affliction's rows on `registry`: the aura-apply row and the aura-remove row of 30108 and the
    /// crit-chance row of 31117; answers 3, the rows registered.
    uint32 RegisterUnstableAffliction(SpellHandlerRegistry& registry);

    /// The backlash for a periodic effect of `base` and a warlock of `spellPower` Shadow spell power: 2 x 9 x `base` +
    /// 9 x 0.2 x `spellPower`, the fraction cut off; a `base` or a `spellPower` below 0 counts as 0, so that 0 and 0
    /// make 0, and the sum is held to the largest int32.
    int32 UnstableAfflictionBacklash(int32 base, int32 spellPower);
}

#endif
