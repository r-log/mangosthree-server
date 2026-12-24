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

#ifndef MANGOSSERVER_SPELLS_CLASSES_DEATHKNIGHT_PESTILENCE_H
#define MANGOSSERVER_SPELLS_CLASSES_DEATHKNIGHT_PESTILENCE_H

#include "spells/classes/deathknight/DeathKnight.h"

/**
 * @file Pestilence.h
 * @brief Pestilence (50842): the knight's own Blood Plague and Frost Fever spread from the target.
 *
 * Its effect 2 (the area script effect) spreads the diseases of the knight's own that the cast's explicit target holds
 * to every other unit hit, by a triggered cast of each, and gives the new holder the share of the source's tick that
 * the spell's effect 1 holds (50 percent; Contagion raises it). A unit that holds the knight's own disease with a
 * higher tick than the copy keeps it, neither cut nor refreshed. Pestilence.cpp registers one dummy-effect row.
 */

namespace DeathKnight
{
    /// Registers Pestilence's dummy-effect row on `registry`; answers 1, the rows registered.
    uint32 RegisterPestilence(SpellHandlerRegistry& registry);

    /// The tick of a spread disease: `percent` of the source's tick `sourceAmount`.
    int32 PestilenceCopyAmount(int32 sourceAmount, int32 percent);

    /// Whether a disease of the knight's own with tick `heldAmount` gives way to a copy with tick `copyAmount`.
    bool PestilenceReplaces(int32 heldAmount, int32 copyAmount);
}

#endif
