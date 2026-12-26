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

#ifndef MANGOSSERVER_SPELLS_CLASSES_DRUID_RESTORATION_GIFTOFTHEEARTHMOTHER_H
#define MANGOSSERVER_SPELLS_CLASSES_DRUID_RESTORATION_GIFTOFTHEEARTHMOTHER_H

#include "data/dbc/DBCEnums.h"
#include "spells/classes/druid/Druid.h"

/**
 * @file GiftOfTheEarthmother.h
 * @brief Gift of the Earthmother (51179-51181): the value its ranks give the scripts that pay it.
 *
 * The ranks are known spells that need not be held as auras (rank 2 is not), so the known rank is asked and the
 * client's value of it read. Effect 0 is Lifebloom's bloom, effect 1 Rejuvenation's instant part.
 */

namespace Druid
{
    /// The client's value of effect `eff` of the highest rank `druid` knows; 0 when he knows none.
    int32 EarthmotherPercent(Unit const& druid, SpellEffectIndex eff);

    /// Registers no row; answers 0.
    uint32 RegisterGiftOfTheEarthmother(SpellHandlerRegistry& registry);
}

#endif
