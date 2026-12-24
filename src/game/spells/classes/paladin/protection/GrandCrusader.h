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

#ifndef MANGOSSERVER_SPELLS_CLASSES_PALADIN_PROTECTION_GRANDCRUSADER_H
#define MANGOSSERVER_SPELLS_CLASSES_PALADIN_PROTECTION_GRANDCRUSADER_H

#include "spells/classes/paladin/Paladin.h"

/**
 * @file GrandCrusader.h
 * @brief Grand Crusader (75806, 85043): the leaves of GrandCrusader.cpp.
 *
 * Grand Crusader's proc (10 / 20 percent on a landed Crusader Strike or Hammer of the Righteous) casts 85416 on the
 * paladin: the buff (one charge, 6 seconds) gives the next Avenger's Shield that lands a Holy Power (it casts 98057),
 * and the talent's text has it end Avenger's Shield's cooldown; the shield still costs its mana. GrandCrusader.cpp
 * registers one row, at the aura-apply hook of 85416: at the real apply, the cooldown of Avenger's Shield's category
 * (the client data) is ended for a player.
 */

namespace Paladin
{
    /// Registers the aura-apply row of 85416 on `registry`; answers 1, the rows registered.
    uint32 RegisterGrandCrusader(SpellHandlerRegistry& registry);

    /// The buff Grand Crusader casts on the paladin.
    inline constexpr uint32 GRAND_CRUSADER_BUFF = 85416;
}

#endif
