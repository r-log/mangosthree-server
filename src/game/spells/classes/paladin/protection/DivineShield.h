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

#ifndef MANGOSSERVER_SPELLS_CLASSES_PALADIN_PROTECTION_DIVINESHIELD_H
#define MANGOSSERVER_SPELLS_CLASSES_PALADIN_PROTECTION_DIVINESHIELD_H

#include "spells/classes/paladin/Paladin.h"

/**
 * @file DivineShield.h
 * @brief Divine Shield (642, Protection): the leaf of DivineShield.cpp.
 *
 * DivineShield.cpp registers a pre-hit row on 642 that places Forbearance and its companion aura on the unit the spell
 * hits (Paladin::PlaceForbearance), which is the paladin himself. The client's text reads "Causes Forbearance for
 * $25771d", and the spell's data refuses the cast while he holds the companion aura (61988). Divine Protection (498)
 * places nothing.
 */

namespace Paladin
{
    /// Registers Divine Shield's pre-hit row on `registry`; answers 1, the rows registered.
    uint32 RegisterDivineShield(SpellHandlerRegistry& registry);
}

#endif
