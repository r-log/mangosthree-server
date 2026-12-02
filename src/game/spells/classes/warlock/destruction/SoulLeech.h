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

#ifndef MANGOSSERVER_SPELLS_CLASSES_WARLOCK_SOULLEECH_H
#define MANGOSSERVER_SPELLS_CLASSES_WARLOCK_SOULLEECH_H

#include "spells/classes/warlock/Warlock.h"

/**
 * @file SoulLeech.h
 * @brief Soul Leech (30293, 30295): the leaves of SoulLeech.cpp.
 *
 * The client's text of Soul Leech reads "Your Shadowburn, Soul Fire and Chaos Bolt instantly restore $s1% of your total
 * health and mana when they deal damage and also grant Replenishment": the talent's one effect is a proc-trigger aura
 * with a value (2 and 4) that names the heal 30294, whose two effects restore a percent of the maximum health and of
 * the maximum mana, and the grant is Replenishment (57669), a mana regeneration of 15 seconds that its own targeting
 * gives the ten raid members with the least mana. The world's proc row (spell_proc_event, entry 30293, the second rank
 * takes it) names the three spells and the aura's own chance is 100, so the engine reaches the aura for each of their
 * hits. The engine's own cast of 30294 for this aura type gives the value to the first effect alone, so the heal
 * restores health and no mana and nothing grants Replenishment. SoulLeech.cpp registers one row, the on-proc row of both
 * ranks at the aura's first effect, which casts 30294 at the warlock with the value for both its effects and casts
 * Replenishment at him; there is no internal cooldown.
 */

namespace Warlock
{
    /// The base points of the heal's three effects, as a cast hands them over: a zero keeps that effect's own value.
    struct SoulLeechBasePoints
    {
        int32 points[MAX_EFFECT_INDEX];
    };

    /// Registers Soul Leech's row on `registry`: the on-proc row of 30293 and 30295; answers 2, the rows registered.
    uint32 RegisterSoulLeech(SpellHandlerRegistry& registry);

    /// The base points of the heal 30294 for the aura's value `triggerAmount` (2 or 4): the percent of the maximum health
    /// (the first effect) and of the maximum mana (the second), and 0 for the third, which it has not.
    SoulLeechBasePoints SoulLeechPoints(int32 triggerAmount);
}

#endif
