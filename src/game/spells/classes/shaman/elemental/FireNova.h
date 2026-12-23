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

#ifndef MANGOSSERVER_SPELLS_CLASSES_SHAMAN_ELEMENTAL_FIRENOVA_H
#define MANGOSSERVER_SPELLS_CLASSES_SHAMAN_ELEMENTAL_FIRENOVA_H

#include "spells/classes/shaman/Shaman.h"
#include "Utilities/ObjectGuid.h"

#include <list>

class Unit;

/**
 * @file FireNova.h
 * @brief Fire Nova (1535): each enemy holding the shaman's Flame Shock emits a wave of fire at the enemies around it:
 * the leaves of FireNova.cpp.
 *
 * Fire Nova (1535) holds one dummy effect aimed at the enemies around the shaman, within its second radius index (100
 * yards); the 4.3.4 text reads "Ignites your Flame Shock spell on any nearby enemies, causing each of them to emit a
 * wave of flames". FireNova.cpp keeps from that list the enemies holding the shaman's Flame Shock (8050), casts Fire Nova
 * (8349) at each, triggered, and drops from each wave's own list (effect 1, 10 yards around its target) the unit that
 * emits it: "every other enemy". The 3.3.5 rule, a nova cast by the fire totem, is gone: no totem is needed.
 */

namespace Shaman
{
    /// Registers Fire Nova's three rows on `registry`: the target row and the dummy row of 1535 (effect 0) and the target
    /// row of 8349 (effect 1); answers 3, the rows registered.
    uint32 RegisterFireNova(SpellHandlerRegistry& registry);

    /// Takes out of `targets` every unit that holds no Flame Shock (8050) cast by the shaman of guid `shaman`.
    void KeepFlameShocked(std::list<Unit*>& targets, ObjectGuid const& shaman);

    /// Takes `emitter` out of `targets`: the wave hits every enemy but the one it comes from. Nothing for a NULL emitter.
    void DropEmitter(std::list<Unit*>& targets, Unit const* emitter);
}

#endif
