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

#ifndef MANGOSSERVER_SPELLS_CLASSES_WARLOCK_IMPENDINGDOOM_H
#define MANGOSSERVER_SPELLS_CLASSES_WARLOCK_IMPENDINGDOOM_H

#include "spells/classes/warlock/Warlock.h"

/**
 * @file ImpendingDoom.h
 * @brief Impending Doom's cut of Metamorphosis' cooldown (85106, 85107, 85108): the leaves of ImpendingDoom.cpp.
 *
 * The 4.3.4 client data's text of Impending Doom reads "Increases the chance for your Bane of Doom to summon a demon by
 * $s1% when it deals damage. Also grants your Shadow Bolt, Hand of Gul'dan, Soul Fire, and Incinerate spells a $h% chance
 * to reduce the cooldown of your Demon Form by $s2 sec": the first effect is a flat modifier of Bane of Doom's second
 * effect (+10, +20, +30; BaneOfDoom.cpp reads it through the warlock's own value), the second holds the 15 seconds and
 * the spell's proc chance is the 5, 10 or 15 percent. The world's proc row (the world update 22.16.027) names the four
 * spells in the first effect's mask and the hit of a harmful spell; ImpendingDoom.cpp registers one row for each rank, the
 * on-proc row. A spell that deals damage reaches a modifier aura's on-proc row twice, once for the end of its cast
 * (procEx PROC_EX_CAST_END, no damage yet) and once for each hit, so the row takes the hit only: one cut a cast at most,
 * rolled at the hit.
 */

namespace Warlock
{
    /// Registers Impending Doom's rows on `registry`: the on-proc row of each of the three ranks; answers 3, the rows
    /// registered.
    uint32 RegisterImpendingDoom(SpellHandlerRegistry& registry);

    /// The milliseconds the cut takes off Metamorphosis' cooldown for the talent's `seconds` (the second effect's 15):
    /// `seconds` x 1,000; 0 for `seconds` of 0 or less.
    uint32 ImpendingDoomCutMs(int32 seconds);

    /// Whether the event reaches the cut: it is the talent's first effect (`effIndex`, the modifier; a rank's second effect
    /// holds the seconds and is no proc) and the hit of a harmful spell (`procEx` holds a normal or critical hit, not the end
    /// of the cast).
    bool ImpendingDoomTakes(SpellEffectIndex effIndex, uint32 procEx);
}

#endif
