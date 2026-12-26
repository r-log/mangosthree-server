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

#ifndef MANGOSSERVER_SPELLS_CLASSES_DEATHKNIGHT_ANTIMAGICZONE_H
#define MANGOSSERVER_SPELLS_CLASSES_DEATHKNIGHT_ANTIMAGICZONE_H

#include "spells/classes/deathknight/DeathKnight.h"

/**
 * @file AntiMagicZone.h
 * @brief Anti-Magic Zone (51052, its absorb 50461): the ids and leaves of AntiMagicZone.cpp.
 *
 * The zone is a creature with the client's 10000 health and twice the knight's attack power at the cast. It takes its
 * percent (75) of each magic blow on a member of the group within its radius out of its own health. The blow that
 * empties it is still cut in full, for each unit struck at that moment; then it is gone. Its loss of health is no
 * damage done to it and starts no fight.
 */

namespace DeathKnight
{
    /// Registers the zone's effect-value and absorb rows on `registry`; answers 2, the rows registered.
    uint32 RegisterAntiMagicZone(SpellHandlerRegistry& registry);

    /// Anti-Magic Zone: the spell that puts the zone down, and the aura the zone casts.
    uint32 const ANTI_MAGIC_ZONE = 51052;
    uint32 const ANTI_MAGIC_ZONE_ABSORB = 50461;

    /// What the zone takes of a blow: `percent` of `remaining`, whatever health the zone has left.
    int32 AntiMagicZoneShare(int32 remaining, int32 percent);

    /// What the zone's health is after it pays `share`: never below 1, which marks a zone that is ending.
    uint32 AntiMagicZoneHealthLeft(uint32 health, int32 share);
}

#endif
