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

#ifndef MANGOSSERVER_SPELLS_CLASSES_WARLOCK_INCINERATE_H
#define MANGOSSERVER_SPELLS_CLASSES_WARLOCK_INCINERATE_H

#include "spells/classes/warlock/Warlock.h"

/**
 * @file Incinerate.h
 * @brief Incinerate's bonus on an Immolated target: the leaves of Incinerate.cpp.
 *
 * The client's text of Incinerate reads "Deals $s1 Fire damage to your target and an additional $/6;s1 Fire damage if
 * the target is affected by an Immolate spell": a sixth of the first effect's base damage on top of it, for any
 * warlock's Immolate (348). Incinerate.cpp registers one row, the effect-value row of 29722 at its first effect: the
 * value the hit takes grows by its sixth when the target holds Immolate, before the caster's bonuses are added to it.
 * The 3.3.5 code that added a quarter of the value in the school-damage handler is gone with it.
 */

namespace Warlock
{
    /// Registers Incinerate's row on `registry`: the effect-value row of 29722; answers 1, the rows registered.
    uint32 RegisterIncinerate(SpellHandlerRegistry& registry);

    /// The value of Incinerate's first effect at a target: `value` plus its sixth, the fraction cut off, when the
    /// target holds Immolate (`immolated`); `value` otherwise and for a value of 0 or less.
    int32 IncinerateValue(int32 value, bool immolated);
}

#endif
