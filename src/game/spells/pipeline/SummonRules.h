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

#ifndef MANGOS_H_SUMMONRULES
#define MANGOS_H_SUMMONRULES

#include "Platform/Define.h"

/// The summon rules Spell::EffectSummonType reads, as leaves over the summon's own numbers.

namespace Spells
{
    /// The summon properties (SummonProperties.dbc) of Anti-Magic Zone's and the battlestands' totems: a summon with no
    /// title whose effect value is the totem's health.
    constexpr uint32 kTotemSummonPropertiesBattlestand = 121;
    constexpr uint32 kTotemSummonPropertiesAntiMagicZone = 647;

    /// The summon title (SummonProperties.dbc `Title`) of a totem summon: UNITNAME_SUMMON_TITLE_TOTEM.
    constexpr uint32 kTotemSummonTitle = 4;

    /// How many positions a summon lays out: the value of its effect, one at least, except for a totem. A totem is one
    /// creature whatever its effect says: a summon of the totem title, and of summon properties 121 and 647 (title
    /// none), carries the totem's health in its value, 3,888 for Fire Elemental Totem and 7,400 for Earth Elemental Totem, not
    /// a count. Properties 61 (guardians, totems and statues mixed) keep the value: the engine reads that summon's
    /// creature to tell a totem from a guardian after the list is laid out.
    /// `value` is the effect's value, `title` the properties' title and `propertiesId` their id.
    uint32 SummonPositionCount(int32 value, uint32 title, uint32 propertiesId);
}

#endif
