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

#ifndef MANGOSSERVER_SPELLS_CLASSES_DRUID_THORNS_H
#define MANGOSSERVER_SPELLS_CLASSES_DRUID_THORNS_H

#include "spells/classes/druid/Druid.h"

/**
 * @file Thorns.h
 * @brief Thorns (467): the share of the druid's power its shield gains, and the leaves of Thorns.cpp.
 *
 * The client's text: 16.8% of the spell power, or of the attack power for a druid who knows Mangle (Cat), and the
 * attack power gained from Vengeance does not count. The share is added to the shield's amount when the aura is made
 * (the cast's snapshot); the damage done percents still come at each hit.
 */

namespace Druid
{
    /// Registers Thorns' aura-amount row on `registry`; answers 1, the rows registered.
    uint32 RegisterThorns(SpellHandlerRegistry& registry);

    /// What `power` (spell power or attack power) adds to Thorns: 16.8% of it, rounded; 0 for a power below 0.
    int32 ThornsShare(int32 power);

    /// `attackPower` without what Vengeance gave it: `vengeance`, the attack power of the held buff, times the unit's
    /// attack power `multiplier`.
    float PowerWithoutVengeance(float attackPower, int32 vengeance, float multiplier);
}

#endif
