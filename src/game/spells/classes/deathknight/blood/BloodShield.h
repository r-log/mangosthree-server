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

#ifndef MANGOSSERVER_SPELLS_CLASSES_DEATHKNIGHT_BLOODSHIELD_H
#define MANGOSSERVER_SPELLS_CLASSES_DEATHKNIGHT_BLOODSHIELD_H

#include "spells/classes/deathknight/DeathKnight.h"

struct AfterCastContext;

/**
 * @file BloodShield.h
 * @brief Blood Shield (mastery, 77513): the leaves of BloodShield.cpp.
 *
 * In Blood Presence each Death Strike of a death knight with the mastery leaves a physical absorb (77535, 10 s) of
 * 6.25 percent (the coefficient of the mastery's first effect) times his mastery points of the strike's heal, before
 * any healing-taken effect, overhealing counted, a missed strike too. It adds in full to what is left of the old
 * shield, restarts its time and holds at most his maximum health. It stays when he leaves the presence (assumed).
 */

namespace DeathKnight
{
    /// Registers no row and answers 0: the shield is made by Death Strike's after-cast row, where the heal is known
    /// before the healing-taken effects, which the heal's own cast would already have applied.
    uint32 RegisterBloodShield(SpellHandlerRegistry& registry);

    /// Puts the Blood Shield of a Death Strike whose heal is `heal` on its caster, or adds it to the one he holds.
    void PutBloodShield(AfterCastContext& ctx, double heal);

    /// `percent` percent of `heal`, the fraction dropped; never below 0 or above what a cast's base points hold.
    int32 BloodShieldPoints(float percent, double heal);

    /// What a shield with `left` points holds after `added` more: the sum, at most `maxHealth`.
    int32 BloodShieldKept(int32 left, int32 added, uint32 maxHealth);
}

#endif
