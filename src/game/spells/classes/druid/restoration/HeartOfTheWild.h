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

#ifndef MANGOSSERVER_SPELLS_CLASSES_DRUID_RESTORATION_HEARTOFTHEWILD_H
#define MANGOSSERVER_SPELLS_CLASSES_DRUID_RESTORATION_HEARTOFTHEWILD_H

#include "spells/classes/druid/Druid.h"

/**
 * @file HeartOfTheWild.h
 * @brief Heart of the Wild (17003, 17004, 17005): the stamina its talent adds to Bear Form and the attack power it
 * adds to Cat Form. The intellect is the talent's own aura.
 */

namespace Druid
{
    /// The ranks of Heart of the Wild, the highest first.
    uint32 const HEART_OF_THE_WILD[] = { 17005, 17004, 17003 };

    /// Bear Form's stamina percent with the talent's: the two percents multiplied, as two auras would, and rounded to
    /// the whole percent an aura holds.
    int32 BearStamina(int32 formPercent, int32 talentPercent);

    /// The rows of Heart of the Wild: Cat Form's attack power, Bear Form's passive and the talent's ranks; answers 8.
    uint32 RegisterHeartOfTheWild(SpellHandlerRegistry& registry);
}

#endif
