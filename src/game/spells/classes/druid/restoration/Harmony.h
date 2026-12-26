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

#ifndef MANGOSSERVER_SPELLS_CLASSES_DRUID_RESTORATION_HARMONY_H
#define MANGOSSERVER_SPELLS_CLASSES_DRUID_RESTORATION_HARMONY_H

#include "spells/classes/druid/Druid.h"

/**
 * @file Harmony.h
 * @brief Harmony (77495), the Restoration mastery, over time: a direct heal makes the druid's heals over time stronger
 * (100977), and tier 11's Spirit (90158, 90159) stands with that effect. The direct half is the mastery's own aura.
 */

namespace Druid
{
    /// The percent Harmony adds: the coefficient of its first effect times the mastery points, the fraction kept.
    float HarmonyPercent(float coefficient, float mastery);

    /// The rows of Harmony: the four direct heals, the aura over time (applied and removed) and tier 11's proc check;
    /// answers 7.
    uint32 RegisterHarmony(SpellHandlerRegistry& registry);
}

#endif
