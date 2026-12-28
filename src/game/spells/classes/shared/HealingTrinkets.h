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

#ifndef MANGOSSERVER_SPELLS_CLASSES_SHARED_HEALINGTRINKETS_H
#define MANGOSSERVER_SPELLS_CLASSES_SHARED_HEALINGTRINKETS_H

#include "spells/classes/shared/Shared.h"
#include "Platform/Define.h"

/**
 * @file HealingTrinkets.h
 * @brief The trinkets that answer a healer's spells: Darkmoon Card: Tsunami and the two Fall of Mortality.
 *
 * Their spell_proc_event rows let heal over time ticks in beside direct heals; the row cannot tell a damage over time
 * tick from a direct heal's hit, so the script drops the periodic events that heal nobody.
 */
namespace Shared
{
    /// Whether an event of proc flags `procFlag` and `procEx` can set a healing trinket off: any but a periodic tick
    /// that is no heal.
    bool HealingTrinketHears(uint32 procFlag, uint32 procEx);

    /// Registers the trinkets' proc check. Returns the rows registered.
    uint32 RegisterHealingTrinkets(SpellHandlerRegistry& registry);
}

#endif
