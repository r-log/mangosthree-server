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

#ifndef MANGOSSERVER_SPELLS_AURACONTAINERTYPES_H
#define MANGOSSERVER_SPELLS_AURACONTAINERTYPES_H

#include "Platform/Define.h"

#include <list>
#include <map>
#include <utility>

class Aura;
class SpellAuraHolder;

/**
 * @brief The container types of \ref AuraContainer, for the code that names them without the class.
 *
 * \ref Unit holds its \ref AuraContainer behind a pointer, and its holder map, holder bounds and
 * aura list are part of its interface; they live here so that the header of \ref Unit does not
 * need the class itself.
 */
struct AuraContainerTypes
{
    typedef std::multimap < uint32 /*spellId*/, SpellAuraHolder* > HolderMap;
    typedef std::pair<HolderMap::iterator, HolderMap::iterator> HolderBounds;
    typedef std::pair<HolderMap::const_iterator, HolderMap::const_iterator> HolderConstBounds;
    typedef std::list<Aura*> AuraList;
    typedef std::list<SpellAuraHolder*> HolderList;
};

#endif
