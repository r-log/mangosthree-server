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

#ifndef MANGOSSERVER_SPELLS_CLASSES_SHAMAN_TOTEMS_TOTEMICWRATH_H
#define MANGOSSERVER_SPELLS_CLASSES_SHAMAN_TOTEMS_TOTEMICWRATH_H

#include "spells/classes/shaman/Shaman.h"

/**
 * @file TotemicWrath.h
 * @brief Totemic Wrath (77746) on the fire totems: the leaves of TotemicWrath.cpp.
 *
 * Totemic Wrath makes every fire totem of the shaman give his party and raid within 100 yards 10% more spell power
 * (77747, an area aura of the raid, the second spell of the Searing, Magma, Flametongue and Fire Elemental totems). A
 * totem's second spell is cast at its summon whoever owns it, so TotemicWrath.cpp registers two check-cast rows:
 *  - on 77747: the cast passes only when the totem's owner holds the talent, and is refused without a report else;
 *  - on 52109, Flametongue Totem's own aura (6%, 40 yards): refused without a report while the owner holds the talent,
 *    whose 10% replaces it (the guides' statement that the spell power raid buffs are exclusive).
 */

namespace Shaman
{
    /// Registers the two check-cast rows on `registry`; answers 2, the rows registered.
    uint32 RegisterTotemicWrath(SpellHandlerRegistry& registry);

    /// Whether a fire totem casts Totemic Wrath's aura (77747): when its owner holds the talent.
    bool TotemicWrathCarried(bool ownerHasTalent);

    /// Whether Flametongue Totem casts its own aura (52109): unless its owner holds Totemic Wrath, whose aura replaces it.
    bool FlametongueAuraCast(bool ownerHasTalent);
}

#endif
