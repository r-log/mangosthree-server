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

#ifndef MANGOSSERVER_SPELLS_CLASSES_PRIEST_MASSDISPEL_H
#define MANGOSSERVER_SPELLS_CLASSES_PRIEST_MASSDISPEL_H

#include "spells/classes/priest/Priest.h"

/**
 * @file MassDispel.h
 * @brief Mass Dispel: at most 10 friendly and 10 enemy targets, and which ones: the leaves of MassDispel.cpp.
 *
 * MassDispel.cpp registers three rows. At the select-targets hook of the cast (32375) and of the enemy side's spell
 * (32592), the units the dispel effect (effect 0) takes are cut to 10, those with a Magic effect it can dispel first,
 * then those nearest the point. The cast's effect 1 triggers 32592 at every enemy it lists, so each 32592 would
 * dispel the whole area again: the select-targets row lists no unit for it, and the after-cast row of 32375 casts
 * 32592 once, at the cast's point.
 */

namespace Priest
{
    /// Registers Mass Dispel's rows on `registry`; answers 3, the rows registered.
    uint32 RegisterMassDispel(SpellHandlerRegistry& registry);

    /// Whether a unit (`dispellable`: it holds a Magic effect the dispel removes; `distance`: its distance from the
    /// cast's point) is taken before another: a dispellable one before one that is not, then the nearer.
    bool MassDispelTakenBefore(bool dispellable, float distance, bool otherDispellable, float otherDistance);
}

#endif
