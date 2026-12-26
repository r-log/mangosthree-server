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

#ifndef MANGOSSERVER_SPELLS_CLASSES_DRUID_FERAL_LEADEROFTHEPACK_H
#define MANGOSSERVER_SPELLS_CLASSES_DRUID_FERAL_LEADEROFTHEPACK_H

#include "spells/classes/druid/Druid.h"
#include "data/dbc/SharedDefines.h"

/**
 * @file LeaderOfThePack.h
 * @brief Leader of the Pack (17007): a melee critical strike of a druid in Cat or Bear Form heals him by a share of his
 * maximum health (34299) and gives him a share of his maximum mana (68285). The world database's row of 17007 holds
 * the 6 s between two of them.
 */

namespace Druid
{
    uint32 RegisterLeaderOfThePack(SpellHandlerRegistry& registry);

    /// Whether `form` is Cat Form or Bear Form.
    bool IsFeralForm(ShapeshiftForm form);

    /// Whether a melee event with the hit kinds `procEx` (PROC_EX_*), of a druid in `form`, is one that Leader of the
    /// Pack answers: a critical hit in Cat or Bear Form.
    bool IsCriticalStrikeOfTheForm(ShapeshiftForm form, uint32 procEx);

    /// `percent` of `maximum` in whole points, the fraction dropped.
    int32 PercentOf(uint32 maximum, int32 percent);
}

#endif
