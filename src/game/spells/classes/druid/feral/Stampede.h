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

#ifndef MANGOSSERVER_SPELLS_CLASSES_DRUID_STAMPEDE_H
#define MANGOSSERVER_SPELLS_CLASSES_DRUID_STAMPEDE_H

#include "spells/classes/druid/Druid.h"

/**
 * @file Stampede.h
 * @brief Stampede (78892, 78893): what a Feral Charge gives, in Cat Form and in Bear Form, and what Tiger's Fury gives
 * with four pieces of tier 13 (105735).
 */

namespace Druid
{
    /// The buff that lets the next Ravage! be cast after Feral Charge (Cat): 81021 for the talent's first rank (78892),
    /// 81022 for the second (78893), 0 for any other spell.
    uint32 StampedeStrike(uint32 rank);

    /// The haste buff after Feral Charge (Bear): 81016 for the first rank, 81017 for the second, 0 for any other spell.
    uint32 StampedeHaste(uint32 rank);

    /// Registers the AfterCast rows of the two charges and Tiger's Fury and the AuraRemove and CheckProc rows of the
    /// two buffs on `registry`; answers 7, the rows registered.
    uint32 RegisterStampede(SpellHandlerRegistry& registry);
}

#endif
