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

#ifndef MANGOSSERVER_SPELLS_CLASSES_DRUID_FERAL_FURYSWIPES_H
#define MANGOSSERVER_SPELLS_CLASSES_DRUID_FERAL_FURYSWIPES_H

#include "spells/classes/druid/Druid.h"
#include "data/dbc/SharedDefines.h"

/**
 * @file FurySwipes.h
 * @brief Fury Swipes (48532, 80552, 80553): a white hit of a druid in Cat or Bear Form may strike again (80861). The
 * chances are the client's; the world database's row of 48532 holds the 3 s between two strikes.
 */

namespace Druid
{
    uint32 RegisterFurySwipes(SpellHandlerRegistry& registry);

    /// Whether an event with the flags `procFlag` (PROC_FLAG_*), of a druid in `form`, is one that may strike again: a
    /// white melee hit, no spell's (`bySpell`), in Cat or Bear Form.
    bool IsWhiteHitOfTheForm(ShapeshiftForm form, uint32 procFlag, bool bySpell);
}

#endif
