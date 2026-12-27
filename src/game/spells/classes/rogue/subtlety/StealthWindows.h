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

#ifndef MANGOSSERVER_SPELLS_CLASSES_ROGUE_STEALTHWINDOWS_H
#define MANGOSSERVER_SPELLS_CLASSES_ROGUE_STEALTHWINDOWS_H

#include "Platform/Define.h"

/**
 * @file StealthWindows.h
 * @brief The talents whose buff runs through stealth and for a while after it.
 */

class SpellHandlerRegistry;

class Unit;

namespace Rogue
{
    constexpr uint32 MASTER_OF_SUBTLETY = 31223;        ///< the passive
    constexpr uint32 MASTER_OF_SUBTLETY_BUFF = 31665;
    constexpr uint32 MASTER_OF_SUBTLETY_FADE = 31666;   ///< the 6 s the buff runs on
    constexpr uint32 OVERKILL = 58426;                  ///< the talent
    constexpr uint32 OVERKILL_BUFF = 58427;
    constexpr uint32 SHADOWMELD = 58984;

    enum class WindowStep { None, Start, Keep, Fade };

    /// What a window does when a stealth aura comes (`begins`) or goes: nothing without the talent; Start without a
    /// running buff or with one that is counting down; Keep with an endless one; Fade when no stealth aura is left.
    /// `buffLeftMs` is -1 for an endless buff and 0 for none.
    WindowStep StealthWindow(bool talent, bool begins, bool stealthLeft, int32 buffLeftMs);
    /// `rogue` took the stealth aura `stealth`: every window of a talent of his starts or runs on.
    void StealthBegins(Unit& rogue, uint32 stealth);
    /// `rogue` lost the stealth aura `stealth`: with no other left, every window of a talent of his starts to run out.
    void StealthEnds(Unit& rogue, uint32 stealth);

    /// The rows of StealthWindows.cpp; the number registered.
    uint32 RegisterStealthWindows(SpellHandlerRegistry& registry);
}

#endif
