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

#ifndef MANGOSSERVER_SPELLS_CLASSES_MAGE_FROST_SHATTER_H
#define MANGOSSERVER_SPELLS_CLASSES_MAGE_FROST_SHATTER_H

#include "spells/classes/mage/Mage.h"

/**
 * @file Shatter.h
 * @brief The leaves Shatter.cpp defines for the files and tests that call them.
 */

namespace Mage
{
    /// Shatter's factor on the crit chance of a spell that counts its target as frozen: 3 for a caster who knows the
    /// second rank, 2 for the first, 1 for neither. Defined in Shatter.cpp.
    float ShatterFactor(bool knowsRankOne, bool knowsRankTwo);

    /// The crit chance a hook leaves so that the engine, which then adds the spell's flat crit-chance modifiers
    /// `flatMods`, ends at `factor` times the chance with them: (chance + flatMods) * factor - flatMods. Defined in
    /// Shatter.cpp.
    float ShatterCritChance(float chance, float factor, float flatMods);

    /// Whether `spellId` is a mage spell Shatter's class mask covers: the ones that take its crit factor. Defined in
    /// Shatter.cpp.
    bool ShatterCovers(uint32 spellId);
}

#endif
