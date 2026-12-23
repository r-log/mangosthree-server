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

#ifndef MANGOSSERVER_SPELLS_CLASSES_PALADIN_RETRIBUTION_AVENGINGWRATH_H
#define MANGOSSERVER_SPELLS_CLASSES_PALADIN_RETRIBUTION_AVENGINGWRATH_H

#include "spells/classes/paladin/Paladin.h"

/**
 * @file AvengingWrath.h
 * @brief Avenging Wrath (31884, Retribution) with Sanctified Wrath: the leaves of AvengingWrath.cpp.
 *
 * AvengingWrath.cpp registers an aura-apply row and an aura-remove row on 31884. A paladin who knows a rank of
 * Sanctified Wrath (53375, 90286 and 53376, whose text reads "allows the use of Hammer of Wrath at all times during
 * Avenging Wrath") casts the spell's own aura (57318) at himself as Avenging Wrath's holder lands, and it leaves with
 * the holder. 57318 is an ignore-unit-state aura that holds every state for Hammer of Wrath's class mask alone
 * (UnitAuras::IsIgnoreUnitState), so neither the spell's target aura state (20% or less health) nor the health check of
 * Spell::CheckCast refuses the cast. 57318 has a cooldown of its own (180 s) that every cast starts, triggered ones
 * too, and the talent shortens Avenging Wrath's to 160, 140 or 120 s: the row takes it off the paladin before the
 * cast, so that each Avenging Wrath gets the aura. The ranks' own effects, Hammer of Wrath's critical strike chance
 * and Avenging Wrath's cooldown, are spell modifiers the engine applies without a script.
 */

namespace Paladin
{
    /// Registers Avenging Wrath's aura-apply and aura-remove rows on `registry`; answers 2, the rows registered.
    uint32 RegisterAvengingWrath(SpellHandlerRegistry& registry);

    /// The aura Sanctified Wrath puts on a paladin for the length of Avenging Wrath.
    inline constexpr uint32 SANCTIFIED_WRATH_AURA = 57318;

    /// The three ranks of the talent Sanctified Wrath, as spells a paladin knows.
    inline constexpr uint32 SANCTIFIED_WRATH_RANKS[] = { 53375, 90286, 53376 };

    /// Whether a paladin knows a rank of Sanctified Wrath, given whether he knows each of the three
    /// (SANCTIFIED_WRATH_RANKS, in that order).
    bool KnowsSanctifiedWrath(bool const (&knowsRank)[3]);
}

#endif
