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

#ifndef MANGOSSERVER_SPELLS_CLASSES_DRUID_INNERVATE_H
#define MANGOSSERVER_SPELLS_CLASSES_DRUID_INNERVATE_H

#include "spells/classes/druid/Druid.h"

/**
 * @file Innervate.h
 * @brief Innervate (29166) and its glyph (54832): what Innervate.cpp registers and its leaf.
 *
 * Innervate restores a percent of the target's maximum mana over its duration (patch 4.2.0): the whole percent on the
 * druid himself, a quarter of it on another. With the glyph, innervating another also gives the druid 54833.
 * Dreamstate (33597, 33599) adds its percent to the druid's own.
 */

namespace Druid
{
    /// Registers Innervate's aura-amount and aura-apply rows on `registry`; answers 2, the rows registered.
    uint32 RegisterInnervate(SpellHandlerRegistry& registry);

    /// One tick's mana: `percent` of `maxMana`, a quarter of that when not `onSelf`, over `ticks` ticks; 0 for no
    /// percent or no ticks.
    int32 InnervateTick(uint32 maxMana, int32 percent, bool onSelf, uint32 ticks);
}

#endif
