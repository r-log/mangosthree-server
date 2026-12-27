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

#ifndef MANGOSSERVER_SPELLS_CLASSES_HUNTER_MARKSMANSHIP_STEADYSHOT_H
#define MANGOSSERVER_SPELLS_CLASSES_HUNTER_MARKSMANSHIP_STEADYSHOT_H

#include "Platform/Define.h"
#include "spells/classes/hunter/Hunter.h"

/**
 * @file SteadyShot.h
 * @brief Steady Shot (56641): the focus it gives when its cast ends, and the shot focus rule that Cobra Shot shares.
 */

namespace Hunter
{
    uint32 const STEADY_SHOT_FOCUS = 77443;     ///< the energize of Steady Shot

    /// A shot's focus: `base`, and `termination` more when the target's health percent is at or below `threshold`.
    /// A hunter without Termination passes 0.
    int32 ShotFocus(int32 base, int32 termination, uint32 healthPercent, uint32 threshold);

    /// The focus the energize `energize` gives `hunter` for a shot at `target`: its own value, raised by the
    /// Termination rank he holds (83489, 83490) when the target is low. A NULL target raises nothing.
    int32 ShotFocusOf(Unit const& hunter, uint32 energize, Unit const* target);

    /// Registers the launch row of Steady Shot; answers 1.
    uint32 RegisterSteadyShot(SpellHandlerRegistry& registry);
}

#endif
