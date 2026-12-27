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

#ifndef MANGOSSERVER_SPELLS_CLASSES_HUNTER_MARKSMANSHIP_SHOTFOCUS_H
#define MANGOSSERVER_SPELLS_CLASSES_HUNTER_MARKSMANSHIP_SHOTFOCUS_H

#include "Platform/Define.h"
#include "spells/classes/hunter/Hunter.h"

/**
 * @file ShotFocus.h
 * @brief What Steady Shot and Cobra Shot give beyond their own focus: Glyph of Dazzled Prey (56856) and tier 13's two
 * piece bonus (105732).
 */

namespace Hunter
{
    /// What a shot gives after its bonuses: `focus` and `dazedMore` (Glyph of Dazzled Prey's focus, 0 without the
    /// glyph or a dazed target), both doubled when `doubled` (tier 13).
    int32 ShotFocus(int32 focus, int32 dazedMore, bool doubled);

    /// The same for `hunter` and the shot's `target` as the cast ends, from the shot's own `focus`. A NULL target is
    /// not dazed.
    int32 ShotFocusFor(Unit const& hunter, Unit const* target, int32 focus);

    /// The file adds no row (Steady Shot's and Cobra Shot's rows call ShotFocusFor); answers 0.
    uint32 RegisterShotFocus(SpellHandlerRegistry& registry);
}

#endif
