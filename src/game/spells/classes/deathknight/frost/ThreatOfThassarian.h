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

#ifndef MANGOSSERVER_SPELLS_CLASSES_DEATHKNIGHT_THREATOFTHASSARIAN_H
#define MANGOSSERVER_SPELLS_CLASSES_DEATHKNIGHT_THREATOFTHASSARIAN_H

#include "spells/classes/deathknight/DeathKnight.h"

/**
 * @file ThreatOfThassarian.h
 * @brief Threat of Thassarian (65661, 66191, 66192) and the off-hand strikes: the rows of ThreatOfThassarian.cpp.
 *
 * With a one-handed weapon in each hand, the cast of Death Strike, Obliterate, Plague Strike, Rune Strike, Blood Strike
 * or Frost Strike has the talent's chance to cast that strike's off-hand spell, before the main hand's blow and
 * whatever becomes of it. The off-hand spell is cast by the talent's aura: it costs nothing and its hit starts no proc.
 * Its fixed damage and its attack power part are doubled here, so that the server's halving of the off hand leaves the
 * client's own values.
 */

namespace DeathKnight
{
    /// Registers the launch rows of the six strikes and the effect-value rows of the six off-hand spells; answers 12,
    /// the rows registered.
    uint32 RegisterThreatOfThassarian(SpellHandlerRegistry& registry);

    /// The off-hand spell of the strike `strike`; 0 for any other spell.
    uint32 OffHandStrikeOf(uint32 strike);

    /// The fixed part an off-hand strike hands to the weapon damage rule, from the client's `value`: twice that, which
    /// the server's halving of the off hand takes back (assumed: the client's row is halved once already).
    int32 OffHandFixedValue(int32 value);
}

#endif
