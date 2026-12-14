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

#ifndef MANGOSSERVER_SPELLS_CLASSES_WARRIOR_TASTEFORBLOOD_H
#define MANGOSSERVER_SPELLS_CLASSES_WARRIOR_TASTEFORBLOOD_H

#include "spells/classes/warrior/Warrior.h"

/**
 * @file TasteForBlood.h
 * @brief Taste for Blood: the leaf of TasteForBlood.cpp.
 *
 * The three ranks (56636, 56637, 56638) cast 60503 (the Overpower window) from their first effect when Rend ticks. The
 * proc effect and its limiter (the row's cooldown, 5000 ms) are data; TasteForBlood.cpp registers the one rule the
 * data lacks: a tick that dealt nothing (a tick an absorb took whole) opens no window.
 */

namespace Warrior
{
    /// Registers the three ranks' rows on `registry`; answers the rows registered.
    uint32 RegisterTasteForBlood(SpellHandlerRegistry& registry);

    /// Whether a proc of the event's `damage` opens the window: only a tick that dealt damage does.
    bool TasteForBloodOpens(uint32 damage);
}

#endif
