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

#ifndef MANGOSSERVER_SPELLS_CLASSES_SHAMAN_RESTORATION_HEALINGWAVE_H
#define MANGOSSERVER_SPELLS_CLASSES_SHAMAN_RESTORATION_HEALINGWAVE_H

#include "spells/classes/shaman/Shaman.h"

/**
 * @file HealingWave.h
 * @brief Glyph of Healing Wave (55440): the proc that heals the shaman for a share of his Healing Wave on another: the
 * leaves of HealingWave.cpp.
 *
 * Effect 0 holds the percent (20) and the proc row's mask names Healing Wave. A Healing Wave on another casts 55533 at
 * the shaman for the percent of the heal; one on himself casts nothing. The rule is the engine's old dummy-proc row
 * (UnitAuraProcHandlerHandlers.cpp) moved here whole.
 */

namespace Shaman
{
    /// Registers the Glyph of Healing Wave's on-proc row (55440) on `registry`; answers 1, the rows registered.
    uint32 RegisterHealingWave(SpellHandlerRegistry& registry);

    /// The heal 55533 gives: `percent` of `heal`, rounded down; 0 for a percent or a heal of 0 or less.
    int32 GlyphOfHealingWaveHeal(int32 percent, uint32 heal);

    /// Whether the glyph answers a Healing Wave: only a heal of another unit does, so false when `healedHimself`.
    bool GlyphOfHealingWaveProcs(bool healedHimself);
}

#endif
