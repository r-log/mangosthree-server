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

#ifndef MANGOSSERVER_SPELLS_CLASSES_WARLOCK_HAUNT_H
#define MANGOSSERVER_SPELLS_CLASSES_WARLOCK_HAUNT_H

#include "spells/classes/warlock/Warlock.h"

/**
 * @file Haunt.h
 * @brief Haunt's returning soul (48181, 48210): the leaves of Haunt.cpp.
 *
 * The client's text reads "When the Haunt spell ends or is dispelled, the soul returns to you, healing you ...": the
 * target casts the heal (48210, a heal with no damage class, so no healing bonus and no crit) at the warlock when the
 * aura ends. The retail 4.3.4 sniff (build 15595, 2012-05-28) shows what it heals: the damage the hit dealt plus what
 * the target's shields absorbed of it. A hit that dealt 0 and had 2,765 absorbed heals 2,765 (packets 72214 and 76386),
 * a crit of 15,528 heals 15,528 (packets 114286 and 115748), a hit of 3,409 heals 3,409 (packets 56046 and 57230, the
 * part the target resisted is not counted), and an aura that ends early heals as well (packet 44012).
 *
 * Haunt.cpp registers two rows. The after-hit row of 48181 keeps the heal in the script word of the Haunt holder's
 * second effect (the dummy aura's own slot, whose 100 the client's data holds and nothing reads), as the hit dealt it
 * (Warlock::HauntHealAmount). The aura-remove row of 48181 casts the heal for that word when the holder goes, for every
 * removal but the holder's deletion. A hit that kills the target has the target's death remove the holder before the
 * after-hit row runs, with a word of 0 and so no heal; the after-hit row then finds no holder and casts the heal at
 * once, so a killing hit heals once. The 3.3.5 code that stored the damage in the aura's amount before the hit was
 * dealt, and so counted what the target's shields took as nothing, is gone with it.
 */

namespace Warlock
{
    /// Registers Haunt's rows on `registry`: the after-hit row and the aura-remove row of 48181; answers 2, the rows
    /// registered.
    uint32 RegisterHaunt(SpellHandlerRegistry& registry);

    /// What the soul heals for a hit that dealt `dealt` and had `absorbed` absorbed: their sum, held to the largest
    /// int32; 0 for a hit that dealt and absorbed nothing, which heals nothing. What the target resisted is not part
    /// of either.
    int32 HauntHealAmount(uint32 dealt, uint32 absorbed);
}

#endif
