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

#ifndef MANGOSSERVER_SPELLS_CLASSES_ROGUE_COMBATPOTENCY_H
#define MANGOSSERVER_SPELLS_CLASSES_ROGUE_COMBATPOTENCY_H

#include "spells/classes/rogue/Rogue.h"

/**
 * @file CombatPotency.h
 * @brief Combat Potency: the leaf of CombatPotency.cpp.
 *
 * The client's text reads "Gives your successful off-hand melee attacks and Main Gauche attacks a chance to generate
 * Energy". The talent's ranks (35541, 35550, 35551) hold no class mask and each casts its own energy spell; a
 * check-proc row on each rank says which events start them.
 */

namespace Rogue
{
    /// Whether a landed event starts Combat Potency: one made with the off hand, a white swing (`spellId` 0) or an
    /// ability whose client data asks for the off-hand weapon, or Main Gauche's strike.
    bool StartsCombatPotency(uint32 spellId, bool offHand);

    /// Registers the three ranks' rows on `registry`; answers 3, the rows registered.
    uint32 RegisterCombatPotency(SpellHandlerRegistry& registry);
}

#endif
