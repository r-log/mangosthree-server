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

#ifndef MANGOSSERVER_SPELLS_CLASSES_WARLOCK_CURSEOFGULDAN_H
#define MANGOSSERVER_SPELLS_CLASSES_WARLOCK_CURSEOFGULDAN_H

#include "spells/classes/warlock/Warlock.h"

/**
 * @file CurseOfGuldan.h
 * @brief The crit chance a Curse of Gul'dan (86000) gives the abilities of a warlock's demon: the leaves of
 * CurseOfGuldan.cpp.
 *
 * The client's text of Hand of Gul'dan reads "an increased 10% chance to be critically hit by any Warlock demons"; the
 * curse's own effect is a dummy aura at 10. CurseOfGuldan.cpp registers a crit chance row on each of nine abilities of the
 * demons, each a school damage or weapon damage spell of a warlock demon's skill line or of the Doomguard: Firebolt
 * 3110, Torment 3716, Whiplash 6360, Lash of Pain 7814, Pursuit 30153, Legion Strike 30213, Shadow Bite 54049, Doom Bolt
 * 85692 and Felstorm's tick 89753. The row adds the curse's amount to the chance when the caster is a creature whose
 * owner is a warlock player and the victim holds the curse, whoever cast it; a victim that holds two curses holds one
 * spell, whose amount is read once, so it is raised by 10 once. Swings are no ability and never reach the row.
 */

namespace Warlock
{
    /// Registers the crit chance rows of the nine abilities on `registry`; answers 9, the rows registered.
    uint32 RegisterCurseOfGuldan(SpellHandlerRegistry& registry);

    /// The percent the curse adds to the crit chance of an ability: `amount` (the curse's own effect, 10) when the caster
    /// is a demon of a warlock (`demonOfAWarlock`) and the victim holds the curse (`victimHoldsCurse`); 0 otherwise.
    int32 CurseOfGuldanBonus(bool demonOfAWarlock, bool victimHoldsCurse, int32 amount);
}

#endif
