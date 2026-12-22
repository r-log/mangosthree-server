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

#ifndef MANGOSSERVER_SPELLS_CLASSES_PALADIN_RETRIBUTION_HAMMEROFWRATH_H
#define MANGOSSERVER_SPELLS_CLASSES_PALADIN_RETRIBUTION_HAMMEROFWRATH_H

#include "spells/classes/paladin/Paladin.h"

/**
 * @file HammerOfWrath.h
 * @brief Hammer of Wrath (24275, Retribution): the leaves of HammerOfWrath.cpp.
 *
 * The client's text reads "Hurls a hammer that strikes an enemy for $s1 Holy damage. Only usable on enemies that have
 * 20% or less health." The damage, its attack power share and its range come from the client data and the engine;
 * HammerOfWrath.cpp holds the one part a script gives, Divine Purpose: Hammer of Wrath is one of the seven attacks the
 * talent names, so an after-cast row rolls it once for a cast that landed on an enemy (Paladin::RollDivinePurpose).
 */

namespace Paladin
{
    /// Registers Hammer of Wrath's after-cast row (24275) on `registry`; answers 1, the rows registered.
    uint32 RegisterHammerOfWrath(SpellHandlerRegistry& registry);
}

#endif
