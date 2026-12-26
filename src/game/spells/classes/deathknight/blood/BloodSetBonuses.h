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

#ifndef MANGOSSERVER_SPELLS_CLASSES_DEATHKNIGHT_BLOODSETBONUSES_H
#define MANGOSSERVER_SPELLS_CLASSES_DEATHKNIGHT_BLOODSETBONUSES_H

#include "spells/classes/deathknight/DeathKnight.h"

/**
 * @file BloodSetBonuses.h
 * @brief The Blood set bonuses of tiers 8, 12 and 13.
 *
 * Tier 8 four pieces (64745): every Anti-Magic Shell also casts 64748. Tier 12 two pieces (98956): every landed melee
 * attack burns the target (98957, whose disease count unholy/Diseases.h reads); four pieces (98966): 101162 when
 * Dancing Rune Weapon's parry (81256) ends. Tier 13 two pieces (105552): 105582 when a hit takes him below the bonus's
 * health percent, once in 45 s (105582's cooldown, which a login or a change of armour keeps); four pieces
 * (105587): Vampiric Blood also puts 105588 on his party and raid. A member under a Vampiric Blood of his own gets
 * none, as the client data says (105588 refuses a target that holds 55233), nor does the knight himself (its
 * attribute leaves its caster out).
 */

namespace DeathKnight
{
    /// Registers the set bonuses' rows on `registry`; answers the rows registered.
    uint32 RegisterBloodSetBonuses(SpellHandlerRegistry& registry);

    /// What Vampiric Brood gives of Vampiric Blood's `effect` percent: `share` percent of it, the fraction dropped.
    int32 VampiricBroodAmount(int32 effect, int32 share);
}

#endif
