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

#ifndef MANGOSSERVER_SPELLS_CLASSES_DEATHKNIGHT_MERCILESSCOMBAT_H
#define MANGOSSERVER_SPELLS_CLASSES_DEATHKNIGHT_MERCILESSCOMBAT_H

#include "spells/classes/deathknight/DeathKnight.h"

struct DamageDoneContext;
class Unit;

/**
 * @file MercilessCombat.h
 * @brief Merciless Combat (49024, 49538): Icy Touch, Howling Blast, Obliterate and Frost Strike, both hands, hit
 * harder on a target below 35% health.
 *
 * MercilessCombat.cpp registers the done-damage rows of Icy Touch, Howling Blast and Frost Strike's two hands.
 * Obliterate's two hands already hold a done-damage row for the diseases (unholy/Diseases.cpp), and a key holds one
 * row, so that row calls ApplyMercilessCombat.
 */

namespace DeathKnight
{
    /// Registers the done-damage rows of the four strikes on `registry`; answers the rows registered.
    uint32 RegisterMercilessCombat(SpellHandlerRegistry& registry);

    /// The talent's factor for its `amount` (percent; 0 without the talent) on a target at `healthPercent`.
    float MercilessCombatFactor(int32 amount, float healthPercent);

    /// The factor of `caster`'s talent on `victim`.
    float MercilessCombatMultiplier(Unit const& caster, Unit const& victim);

    /// The factor taken into a direct hit's done multiplier; a periodic amount is left alone.
    void ApplyMercilessCombat(DamageDoneContext& ctx);
}

#endif
