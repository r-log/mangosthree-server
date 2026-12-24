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

#ifndef MANGOSSERVER_SPELLS_CLASSES_PALADIN_HOLY_DIVINEFAVOR_H
#define MANGOSSERVER_SPELLS_CLASSES_PALADIN_HOLY_DIVINEFAVOR_H

#include "spells/classes/paladin/Paladin.h"

/**
 * @file DivineFavor.h
 * @brief Divine Favor and the Holy tier 10 two-piece bonus: the leaves of DivineFavor.cpp.
 *
 * DivineFavor.cpp registers an after-cast row on Divine Favor (31842). A paladin who holds the 2-piece set bonus of the
 * Holy tier 10 set (70755) casts Divine Illumination (71166) at himself when the cast is over: his healing done is 35
 * percent higher for 15 seconds.
 */

namespace Paladin
{
    /// Divine Favor, the Holy tier 10 two-piece bonus and the aura it gives (healing done +35 percent, 15 seconds).
    inline constexpr uint32 DIVINE_FAVOR = 31842;
    inline constexpr uint32 T10_HOLY_TWO_PIECE = 70755;
    inline constexpr uint32 DIVINE_ILLUMINATION = 71166;

    /// Registers Divine Favor's after-cast row on `registry`; answers 1, the rows registered.
    uint32 RegisterDivineFavor(SpellHandlerRegistry& registry);
}

#endif
