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

#ifndef MANGOSSERVER_SPELLS_CLASSES_DRUID_RESTORATION_NATURESBOUNTY_H
#define MANGOSSERVER_SPELLS_CLASSES_DRUID_RESTORATION_NATURESBOUNTY_H

#include "spells/classes/druid/Druid.h"

/**
 * @file NaturesBounty.h
 * @brief Nature's Bounty (17074-17076), its faster Nourish: the row of NaturesBounty.cpp.
 *
 * While three or more living units hold the druid's Rejuvenation, himself and units outside his group included, he
 * holds 96206 with his rank's share of Nourish's cast time. He is counted again when a Rejuvenation of his is put on a
 * unit and when one leaves it; a renewal is counted by the apply that follows it. A Rejuvenation the tier 10 set's jump
 * cast (70691) counts as one of his. The talent gone takes 96206 with it.
 */

namespace Druid
{
    /// The share of Nourish's cast time taken off: `rankPercent` for three or more `targets`, else 0.
    int32 NourishHaste(uint32 targets, int32 rankPercent);

    /// Puts 96206 on `druid`, or takes it off, as the number of units that hold his Rejuvenation says. Nothing off the
    /// thread that owns him.
    void CountRejuvenations(Unit& druid);

    /// Registers the rows of the Rejuvenations and of the talent's ranks on `registry`; answers 6, the rows registered.
    uint32 RegisterNaturesBounty(SpellHandlerRegistry& registry);
}

#endif
