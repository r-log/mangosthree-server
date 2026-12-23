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

#ifndef MANGOSSERVER_SPELLS_CLASSES_WARRIOR_STANCEMASTERY_H
#define MANGOSSERVER_SPELLS_CLASSES_WARRIOR_STANCEMASTERY_H

#include "spells/classes/warrior/Warrior.h"

class Unit;

/**
 * @file StanceMastery.h
 * @brief How much rage a warrior keeps when he changes stance: Stance Mastery and Tactical Mastery, the leaves of
 * StanceMastery.cpp.
 *
 * StanceMastery.cpp registers three rows. At the aura-apply hook of each stance (Battle 2457, Defensive 71, Berserker
 * 2458), once the stance's holder is on the warrior, the rage he holds above StanceRageCap is set to it. The cap is
 * ten times the client's rage points of Stance Mastery (12678) and of Tactical Mastery (12295, or 12676 for the second
 * rank), each counted when he knows the spell.
 */

namespace Warrior
{
    /// Registers the three stance rows on `registry`; answers 3, the rows registered.
    uint32 RegisterStanceMastery(SpellHandlerRegistry& registry);

    /// The most rage, in internal units (10 for each rage), a warrior keeps through a stance change, from what he
    /// knows: `stanceMastery` is Stance Mastery (12678), `tacticalMasteryRank` is 0 for none, 1 for 12295, 2 for 12676.
    /// Each spell's points are read from effect 0 of the client's data, 25 for 12678, 25 for 12295 and 50 for 12676;
    /// the second rank's points replace the first's, they do not add. 0 when he knows none.
    uint32 StanceRageCap(bool stanceMastery, uint32 tacticalMasteryRank);

    /// StanceRageCap for what `warrior` knows (Unit::HasSpell: Tactical Mastery's aura stands only in Defensive Stance,
    /// so the known spells are read, not the auras).
    uint32 StanceRageCap(Unit const& warrior);

    /// The rage a warrior holds after a stance change: `rage`, held to `cap`.
    uint32 StanceRageKept(uint32 rage, uint32 cap);
}

#endif
