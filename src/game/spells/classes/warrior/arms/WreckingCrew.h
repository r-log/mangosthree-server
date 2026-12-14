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

#ifndef MANGOSSERVER_SPELLS_CLASSES_WARRIOR_WRECKINGCREW_H
#define MANGOSSERVER_SPELLS_CLASSES_WARRIOR_WRECKINGCREW_H

#include "spells/classes/warrior/Warrior.h"

/**
 * @file WreckingCrew.h
 * @brief Wrecking Crew: the ids of WreckingCrew.cpp.
 *
 * The 4.3.4 client's text of Wrecking Crew (46867, 56611) reads "Your Mortal Strike critical hits have a $h% chance to
 * Enrage you, increasing physical damage caused by $57518s1% for $57518d": the ranks are auras (aura 42, 50 and 100
 * percent) that trigger 57518 and 57519 (physical damage done +5 and +10, 12000 ms, dispel type 9), an Enrage. The
 * proc itself, which only a Mortal Strike critical hit starts, is database rows (22.16.039). WreckingCrew.cpp
 * registers one check-proc row on each rank: while Enraged Regeneration heals him no new Enrage effect may be gained
 * (fury/EnragedRegeneration.h), so the proc is refused; every other event passes with Continue and the rows' own masks
 * and hit kinds decide. Enraged Regeneration is taught to every warrior at level 76, so an Arms warrior holds it too;
 * the rows therefore sit in the Arms folder, by the talent's tree.
 */

namespace Warrior
{
    /// Registers the check-proc row of each rank of Wrecking Crew on `registry`; answers 2, the rows registered.
    uint32 RegisterWreckingCrew(SpellHandlerRegistry& registry);

    /// Wrecking Crew's ranks: 46867 (50 percent) and 56611 (100).
    uint32 const WRECKING_CREW_RANK_1 = 46867;
    uint32 const WRECKING_CREW_RANK_2 = 56611;

    /// The Enrages the ranks trigger: 57518 (physical damage +5) and 57519 (+10), 12000 ms each.
    uint32 const WRECKING_CREW_BUFF_RANK_1 = 57518;
    uint32 const WRECKING_CREW_BUFF_RANK_2 = 57519;
}

#endif
