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

#ifndef MANGOSSERVER_ENTITIES_UNIT_POWERAMOUNT_H
#define MANGOSSERVER_ENTITIES_UNIT_POWERAMOUNT_H

#include "Platform/Define.h"
#include "data/dbc/SharedDefines.h"

class Unit;

/**
 * @file PowerAmount.h
 * @brief A unit's signed powers and the auras that answer a power's amount (aura 328).
 *
 * The one signed power is Eclipse: the druid's bar runs from minus its maximum (lunar) to its maximum (solar).
 */

/// The least `power` of `unit` can hold: minus its maximum for the signed Eclipse power, 0 for every other.
int32 LeastPower(Unit const& unit, Powers power);

/// The power's field as a signed number (Eclipse: lunar below 0); 0 for a unit without the power.
int32 SignedPower(Unit const& unit, Powers power);

/// Whether a power that went from `before` to `now` has reached `amount`: from below for an amount above 0, from above
/// for one below 0.
bool ReachesPowerAmount(int32 before, int32 now, int32 amount);

/// Every aura 328 of `unit` that names `power` (its misc value): the holder's script is asked (PowerAmountHook), then
/// the aura's trigger spell is cast at the unit when the amount is reached. Called by Unit::SetPowerByIndex after the
/// field and its packet, for a unit in the world. `emptied` says the bar was emptied (death, a change of map, of
/// specialization, a login), not moved.
void PowerAmountReached(Unit& unit, Powers power, int32 before, int32 now, bool emptied = false);

/// Sets `power` to 0, then asks the aura 328 holders with `emptied` true, a bar that stood at 0 already too: a login
/// restores the saved auras over a bar that was not restored.
void EmptyPower(Unit& unit, Powers power);

#endif
