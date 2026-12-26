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

#ifndef MANGOSSERVER_SPELLS_CLASSES_DRUID_FERAL_SKULLBASH_H
#define MANGOSSERVER_SPELLS_CLASSES_DRUID_FERAL_SKULLBASH_H

#include "spells/classes/druid/Druid.h"

/**
 * @file SkullBash.h
 * @brief Skull Bash (80964 in Bear Form, 80965 in Cat Form): the client's spell has one dummy effect, and the charge
 * and the interrupt it stands for are two more spells that the server casts. A rooted druid cannot bash.
 */

namespace Druid
{
    /// The CheckCast and DummyEffect rows of both Skull Bash spells; answers 4.
    uint32 RegisterSkullBash(SpellHandlerRegistry& registry);

    /// The mana cost increase that Brutal Impact's rank puts on a bashed target: 82364 for 16940, 82365 for 16941,
    /// 0 for any other spell.
    uint32 BrutalImpactCost(uint32 rank);
}

#endif
