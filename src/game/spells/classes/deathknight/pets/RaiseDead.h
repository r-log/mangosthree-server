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

#ifndef MANGOSSERVER_SPELLS_CLASSES_DEATHKNIGHT_RAISEDEAD_H
#define MANGOSSERVER_SPELLS_CLASSES_DEATHKNIGHT_RAISEDEAD_H

#include "spells/classes/deathknight/pets/Ghoul.h"
#include "spells/hooks/AuraRemoveHook.h"

/**
 * @file RaiseDead.h
 * @brief Raise Dead: the leaves of RaiseDead.cpp.
 *
 * Raise Dead (46584) has two dummy effects on the death knight whose values are the summons: the guardian (46585, the
 * Risen Ghoul for a minute) and, with Master of Ghouls (52143), the pet (52150, the Risen Ghoul with no end). The
 * guardian takes the Defensive stance, attacks what its owner attacks and fights on until that unit dies, then takes
 * his next one (the shared guardian AI), and claws by itself; the pet keeps PetAI and its stances. Losing Master of
 * Ghouls (a change of specialization, a talent reset) ends the pet for good, also while it is put away. A second Raise
 * Dead while the pet stands, or one for the pet while he charms a unit, is refused, so the cooldown is kept.
 */

namespace DeathKnight
{
    /// Registers the guardian ghoul's AI (once), Raise Dead's two rows and Master of Ghouls'; answers 3, the rows.
    uint32 RegisterRaiseDead(SpellHandlerRegistry& registry);

    /// Whether an end of Master of Ghouls' aura in `mode` loses the passive. It does not when the aura is replaced by
    /// its own recast, nor when the units' auras are taken down with the player at logout.
    bool MasterOfGhoulsLost(AuraRemoveMode mode);

    /// The name the guardian ghoul's AI is registered under.
    char const* const GHOUL_GUARDIAN_AI = "DeathKnightGhoulAI";
}

#endif
