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

#ifndef MANGOSSERVER_SPELLS_CLASSES_DRUID_BALANCE_NORDRASSILSET_H
#define MANGOSSERVER_SPELLS_CLASSES_DRUID_BALANCE_NORDRASSILSET_H

#include "data/dbc/DBCEnums.h"
#include "data/dbc/SharedDefines.h"
#include "spells/classes/druid/Druid.h"

struct AuraRemoveContext;

/**
 * @file NordrassilSet.h
 * @brief The bonuses of the Nordrassil sets: a Regrowth bonus after leaving a form, and a stronger Starfire.
 */

namespace Druid
{
    /// FormWatcher::left: leaving Cat or Bear Form with 37315 gives 37316, leaving Moonkin Form with 37324 gives
    /// 37325.
    void NordrassilOnLeave(AuraRemoveContext& ctx, ShapeshiftForm form);

    /// The DamageDone row of Starfire (2912): 37327's percent on a victim under Moonfire, Sunfire or Insect Swarm,
    /// whoever cast it; answers 1.
    uint32 RegisterNordrassilSet(SpellHandlerRegistry& registry);
}

#endif
