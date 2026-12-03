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

#ifndef MANGOSSERVER_SPELLS_CLASSES_SHAMAN_ENHANCEMENT_GHOSTWOLF_H
#define MANGOSSERVER_SPELLS_CLASSES_SHAMAN_ENHANCEMENT_GHOSTWOLF_H

#include "spells/classes/shaman/Shaman.h"

/**
 * @file GhostWolf.h
 * @brief Ghost Wolf (2645) and its speed floor (67116): the leaves of GhostWolf.cpp.
 *
 * GhostWolf.cpp registers an aura-apply row and an aura-remove row on 2645. Ghost Wolf's second spell, 67116, holds a
 * minimum-speed aura of 100 percent ("may not slow below normal speed"), which Unit::UpdateSpeed reads as the floor of
 * a slowed unit's speed; the retail client data casts it with every Ghost Wolf. The form's shapeshift boosts
 * (Aura::HandleShapeshiftBoosts) cast it when the form is applied and take it off with the form; the rows make the pair
 * hold whichever way the form was put on or taken off, and cast or remove nothing the boosts already did.
 */

namespace Shaman
{
    /// Registers Ghost Wolf's aura-apply and aura-remove rows on `registry`; answers 2, the rows registered.
    uint32 RegisterGhostWolf(SpellHandlerRegistry& registry);
}

#endif
