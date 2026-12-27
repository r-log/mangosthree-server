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

#ifndef MANGOSSERVER_COMBAT_PETFOCUS_H
#define MANGOSSERVER_COMBAT_PETFOCUS_H

#include "Platform/Define.h"

class Unit;

/**
 * @file PetFocus.h
 * @brief The focus of a hunter's pet: how fast it comes back.
 *
 * It comes back at 5 a second plus a flat field, in steps of 400 ms, in and out of combat, and haste does not speed it
 * (retail 4.3.4 captures: 4.97 to 6.56 a second over 31 runs of 11 pets). The flat field is what the pet's focus
 * percent auras add: the passive 19589, which Bestial Discipline fills.
 */

namespace Combat
{
    /// The time between two payments of a pet's focus.
    uint32 const PET_FOCUS_STEP_MS = 400;

    /// The focus a second a pet regains without auras.
    float const PET_FOCUS_PER_SECOND = 5.0f;

    /// What `percent` of focus percent auras adds a second: the client's flat field.
    float PetFocusFlat(int32 percent);

    /// The focus percent auras of `pet` (SPELL_AURA_MOD_POWER_REGEN_PERCENT, POWER_FOCUS), added up.
    int32 PetFocusPercent(Unit const& pet);
}

#endif
