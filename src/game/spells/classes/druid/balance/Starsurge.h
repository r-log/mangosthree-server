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

#ifndef MANGOSSERVER_SPELLS_CLASSES_DRUID_BALANCE_STARSURGE_H
#define MANGOSSERVER_SPELLS_CLASSES_DRUID_BALANCE_STARSURGE_H

#include "Platform/Define.h"
#include "spells/classes/druid/Druid.h"

/**
 * @file Starsurge.h
 * @brief What hangs on Starsurge (78674) besides its energy: Shooting Stars (93398, 93399) and Glyph of Starsurge
 * (62971).
 *
 * Shooting Stars rolls on the ticks of Moonfire, Sunfire and Insect Swarm: the proc ends Starsurge's cooldown and gives the
 * instant cast (93400), which the next Starsurge spends. The glyph takes its effect 0 in seconds off Starfall's (48505)
 * running cooldown when a Starsurge hits.
 */

namespace Druid
{
    /// Whether a tick of the spell may start Shooting Stars: Moonfire's, Sunfire's and Insect Swarm's.
    bool StartsShootingStars(uint32 procSpell);

    /// Whether a Starsurge whose cast timer started at `castTimeMs` spends Shooting Stars: only one that started at
    /// nothing did use the buff; a Starsurge already under way when the buff came leaves it for the next, which is ready at once.
    bool SpendsShootingStars(uint32 castTimeMs);

    /// Registers the proc rows of Shooting Stars and the glyph and the launch row of Starsurge; answers 7.
    uint32 RegisterStarsurge(SpellHandlerRegistry& registry);
}

#endif
