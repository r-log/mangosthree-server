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

#ifndef MANGOSSERVER_SPELLS_CLASSES_DEATHKNIGHT_GHOUL_H
#define MANGOSSERVER_SPELLS_CLASSES_DEATHKNIGHT_GHOUL_H

#include "spells/classes/deathknight/DeathKnight.h"

/**
 * @file Ghoul.h
 * @brief The death knight's ghouls: the ids the files of this folder and DeathPact.cpp share.
 */

namespace DeathKnight
{
    /// The Risen Ghoul (the guardian and the permanent pet of Raise Dead) and the ghoul of Army of the Dead.
    uint32 const GHOUL_ENTRY = 26125;
    uint32 const ARMY_GHOUL_ENTRY = 24207;

    /// The talent that makes Raise Dead's ghoul a pet.
    uint32 const MASTER_OF_GHOULS = 52143;

    /// Raise Dead as cast, and the guardian summon its first dummy names.
    uint32 const RAISE_DEAD = 46584;
    uint32 const RAISE_DEAD_GUARDIAN = 46585;

    /// The ghoul's abilities and what each dummy casts.
    uint32 const GHOUL_CLAW = 47468;
    uint32 const GHOUL_CLAW_STRIKE = 91776;
    uint32 const GHOUL_GNAW = 47481;
    uint32 const GHOUL_GNAW_STRIKE = 91800;
    uint32 const GHOUL_LEAP = 47482;
    uint32 const GHOUL_LEAP_JUMP = 91809;
    uint32 const GHOUL_HUDDLE = 47484;
    uint32 const GHOUL_HUDDLE_CROUCH = 91838;

    /// What each dummy casts while the ghoul is transformed by Dark Transformation.
    uint32 const GHOUL_SWEEPING_CLAWS = 91778;
    uint32 const GHOUL_MONSTROUS_BLOW = 91797;
    uint32 const GHOUL_SHAMBLING_RUSH = 91802;
    uint32 const GHOUL_PUTRID_BULWARK = 91837;

    /// The ghoul's scaling passives that hold an amount: its stamina and strength, and its crit.
    uint32 const GHOUL_SCALING_STATS = 54566;
    uint32 const GHOUL_SCALING_CRIT = 110474;
    uint32 const GLYPH_OF_RAISE_DEAD = 58686;

    /// Army of the Dead, its summon of one ghoul, and the single-target taunt its ghouls use (Dark Command).
    uint32 const ARMY_OF_THE_DEAD = 42650;
    uint32 const ARMY_SUMMON = 42651;
    uint32 const ARMY_TAUNT = 56222;
}

#endif
