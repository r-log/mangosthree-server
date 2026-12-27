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

#ifndef MANGOSSERVER_SPELLS_CLASSES_ROGUE_COMBAT_REVEALINGSTRIKE_H
#define MANGOSSERVER_SPELLS_CLASSES_ROGUE_COMBAT_REVEALINGSTRIKE_H

#include "spells/classes/rogue/Rogue.h"

/**
 * @file RevealingStrike.h
 * @brief Revealing Strike (84617): the rogue's next finisher on the marked target is stronger.
 */

class Unit;

namespace Rogue
{
    constexpr uint32 REVEALING_STRIKE = 84617;

    /// Whether `spellId` is a finisher Revealing Strike helps and that uses it up: 408, 1943, 2098, 8647, 26679, 32645.
    bool IsRevealedFinisher(uint32 spellId);

    /// The percent `rogue`'s own Revealing Strike on `target` adds to his finisher: 35, or 45 with its glyph; 0 without
    /// one.
    int32 RevealedPercent(Unit const& rogue, Unit const& target);

    /// What `percent` adds to a finisher's time of `whole` ms; with a `limit` above 0 the two together stay within it.
    int32 RevealedExtraMs(int32 whole, int32 percent, int32 limit);

    /// Registers the finishers' damage and duration rows and the row that keeps the charge; answers 7.
    uint32 RegisterRevealingStrike(SpellHandlerRegistry& registry);
}

#endif
