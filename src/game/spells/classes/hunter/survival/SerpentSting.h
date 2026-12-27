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

#ifndef MANGOSSERVER_SPELLS_CLASSES_HUNTER_SERPENTSTING_H
#define MANGOSSERVER_SPELLS_CLASSES_HUNTER_SERPENTSTING_H

#include "spells/classes/hunter/Hunter.h"

/**
 * @file SerpentSting.h
 * @brief Cobra Shot (77767) on the hunter's Serpent Sting (1978, 88453, 88466): the sting on the target lasts longer.
 *
 * Effect 1 of Cobra Shot holds the seconds (6). The hunter's own sting is lengthened by them (AuraHandle::Prolong, up
 * to its whole duration plus the time to the next tick); its amount, period and running tick are kept. A shot that
 * misses runs no effect. SerpentSting.cpp registers one dummy-effect row.
 */

namespace Hunter
{
    /// Registers the dummy-effect row of Cobra Shot's effect on Serpent Sting on `registry`; answers 1, the rows
    /// registered.
    uint32 RegisterSerpentSting(SpellHandlerRegistry& registry);
}

#endif
