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

#ifndef MANGOSSERVER_SPELLS_CLASSES_PALADIN_HOLY_TOWEROFRADIANCE_H
#define MANGOSSERVER_SPELLS_CLASSES_PALADIN_HOLY_TOWEROFRADIANCE_H

#include "spells/classes/paladin/Paladin.h"

/**
 * @file TowerOfRadiance.h
 * @brief Tower of Radiance (84800, 85511 and 85512, the Holy talent): the leaves of TowerOfRadiance.cpp.
 *
 * The client's text: "Healing the target of your Beacon of Light with Flash of Light or Divine Light has a chance to
 * generate a charge of Holy Power. In addition, casting Holy Radiance will always generate one charge of Holy Power."
 * The three ranks hold their chance (33, 66 and 100) as the base points of the first effect, which is a proc trigger
 * (the first two ranks, aura 42) or a dummy (the third) naming the energize 88852. The rows are the database's: one
 * spell_proc_event row on the first rank (copied to the higher ranks by the table) names the heals that can start it,
 * procFlags and a custom chance of 100. The row must never exist without this file, which makes the chance the rank's
 * own and asks for the Beacon: the check row refuses an event whose healed unit holds no Beacon from the paladin and
 * rolls the rank's chance, and the proc row casts the energize on the paladin. The second effect, the flat point on
 * Holy Radiance's energize, is a modifier and never procs.
 */

namespace Paladin
{
    /// Registers Tower of Radiance's check-proc and on-proc rows (the three ranks, each) on `registry`; answers 6, the
    /// rows registered.
    uint32 RegisterTowerOfRadiance(SpellHandlerRegistry& registry);
}

#endif
