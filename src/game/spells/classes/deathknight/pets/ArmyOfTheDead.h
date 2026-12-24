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

#ifndef MANGOSSERVER_SPELLS_CLASSES_DEATHKNIGHT_ARMYOFTHEDEAD_H
#define MANGOSSERVER_SPELLS_CLASSES_DEATHKNIGHT_ARMYOFTHEDEAD_H

#include "spells/classes/deathknight/pets/Ghoul.h"

/**
 * @file ArmyOfTheDead.h
 * @brief Army of the Dead: the leaves of ArmyOfTheDead.cpp.
 *
 * Army of the Dead (42650) summons a ghoul (42651, creature 24207) every half second of its channel. Each takes the
 * knight's strength, stamina, crit, haste and hit at its summon (GhoulScaling.h, without the Raise Dead glyph), stands
 * in the Aggressive stance, takes its owner's victim first and taunts each new victim of its that is a creature and no
 * boss (Dark Command; the Ghoul Taunt 43263 reaches every enemy within 15 yards, a boss too). While the knight
 * channels, the damage he takes falls by his dodge plus parry chance.
 */

namespace DeathKnight
{
    /// Registers the Army ghoul's AI (once) and the AuraAmount row of 42650; answers 1, the row.
    uint32 RegisterArmyOfTheDead(SpellHandlerRegistry& registry);

    /// The percent the damage a channelling knight takes changes by: -(`dodge` + `parry`), at least -100.
    int32 ArmyDamageTaken(float dodge, float parry);

    /// Whether a creature of template rank `rank` and type flags `typeFlags` is one an Army ghoul may taunt: not a world
    /// boss by its rank, nor one the client shows as a boss (a raid's bosses are rank 1 with that flag).
    bool ArmyMayTaunt(uint32 rank, uint32 typeFlags);

    /// The name the Army ghoul's AI is registered under.
    char const* const ARMY_GHOUL_AI = "DeathKnightArmyAI";
}

#endif
