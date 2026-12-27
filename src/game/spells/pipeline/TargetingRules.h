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

#ifndef MANGOSSERVER_SPELLS_PIPELINE_TARGETINGRULES_H
#define MANGOSSERVER_SPELLS_PIPELINE_TARGETINGRULES_H

class Unit;

/**
 * @file TargetingRules.h
 * @brief Who may not be aimed at: the units under SPELL_AURA_INTERFERE_TARGETING (Camouflage, Smoke Bomb).
 */

namespace Spells
{
    /// Whether one such holder of the target refuses the caster: the caster is hostile and out of melee reach of the
    /// target, and does not stand under that spell of the same aura caster (the same cloud of smoke).
    bool TargetingInterfered(bool holds, bool hostile, bool inMeleeReach, bool sharesSpell);

    /// The same over `target`'s holders: whether `caster` may not aim a spell or a ranged attack at it.
    bool TargetingInterfered(Unit const& caster, Unit const& target);
}

#endif
