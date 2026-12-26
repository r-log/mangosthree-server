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

#ifndef MANGOSSERVER_SPELLS_CLASSES_DRUID_SOLARBEAM_H
#define MANGOSSERVER_SPELLS_CLASSES_DRUID_SOLARBEAM_H

#include "spells/classes/druid/Druid.h"

/**
 * @file SolarBeam.h
 * @brief Solar Beam (78675): what SolarBeam.cpp registers.
 *
 * The beam interrupts its target when it is cast and then renews a silence of 1.25 s (81261) every half second on each
 * enemy within 5 yards of its place, so an enemy that walks out stays silenced for at most 1.25 s. The glyph makes the
 * beam last 15 s instead of 10. Nothing ends the beam early; the druid's death takes its periodic aura off him as any
 * other aura, and the silences stop with it.
 */

namespace Druid
{
    /// Registers Solar Beam's periodic-tick row on `registry`; answers 1, the rows registered.
    uint32 RegisterSolarBeam(SpellHandlerRegistry& registry);
}

#endif
