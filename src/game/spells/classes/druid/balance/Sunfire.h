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

#ifndef MANGOSSERVER_SPELLS_CLASSES_DRUID_BALANCE_SUNFIRE_H
#define MANGOSSERVER_SPELLS_CLASSES_DRUID_BALANCE_SUNFIRE_H

#include "Platform/Define.h"
#include "spells/classes/druid/Druid.h"

struct AuraApplyContext;
struct AuraRemoveContext;

/**
 * @file Sunfire.h
 * @brief Sunfire (93401): while Eclipse (Solar) is held, the Moonfire button is Sunfire.
 */

namespace Druid
{
    /// The Eclipse watcher of the button: Eclipse (Solar) puts the swap (94338) on a druid who has the talent, and its
    /// end takes it off. The Lunar Eclipse changes nothing.
    void SunfireBegins(AuraApplyContext& ctx, bool solar);
    void SunfireEnds(AuraRemoveContext& ctx, bool solar);

    /// The button has no row of its own (Eclipse.cpp calls the watcher); answers 0.
    uint32 RegisterSunfire(SpellHandlerRegistry& registry);
}

#endif
