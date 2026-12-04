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

#ifndef MANGOSSERVER_SPELLS_CLASSES_SHAMAN_RESTORATION_NATURESGUARDIAN_H
#define MANGOSSERVER_SPELLS_CLASSES_SHAMAN_RESTORATION_NATURESGUARDIAN_H

#include "spells/classes/shaman/Shaman.h"

/**
 * @file NaturesGuardian.h
 * @brief Nature's Guardian (30881, 30883, 30884): the proc that raises the shaman's maximum health when a hit leaves
 * him low: the leaves of NaturesGuardian.cpp.
 *
 * Effect 0 holds the rank's percent (5, 10, 15) and names a trigger spell the client data lacks; effect 1 holds the
 * threshold (30). A hit that leaves the shaman under the threshold casts 31616 (maximum health up for 10 s) at him and
 * cuts his threat on the attacker; the row's 30 second cooldown is kept on 31616. The rule is the server's own, moved
 * from the engine's proc arm by the user's ruling of 2026-12-04: a threshold check on the hit's damage as the engine
 * passes it, not a crossing.
 */

namespace Shaman
{
    /// Registers Nature's Guardian's on-proc rows (30881, 30883, 30884) on `registry`; answers 3, the rows registered.
    uint32 RegisterNaturesGuardian(SpellHandlerRegistry& registry);

    /// Whether a hit of `damage` fires the talent: the health it leaves, `health` - `damage`, is under `threshold`
    /// percent of `maxHealth` (the share rounded down). False for a maximum of 0.
    bool NaturesGuardianFires(uint32 health, uint32 damage, uint32 maxHealth, int32 threshold);

    /// The maximum health 31616 adds: `rankPercent` of `maxHealth`, rounded down; 0 for a percent of 0 or less.
    int32 NaturesGuardianHealth(int32 rankPercent, uint32 maxHealth);
}

#endif
