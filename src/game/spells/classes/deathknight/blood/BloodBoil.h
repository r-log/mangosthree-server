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

#ifndef MANGOSSERVER_SPELLS_CLASSES_DEATHKNIGHT_BLOODBOIL_H
#define MANGOSSERVER_SPELLS_CLASSES_DEATHKNIGHT_BLOODBOIL_H

#include "spells/classes/deathknight/DeathKnight.h"

/**
 * @file BloodBoil.h
 * @brief Blood Boil (48721): more damage on a target that holds the knight's own Blood Plague or Frost Fever.
 *
 * On such a target the hit gains 95 at level 85, scaled by level as the spell's own value is, and 0.035 of the knight's
 * attack power; neither number is in the client's data. BloodBoil.cpp registers one effect-value row on effect 0.
 */

namespace DeathKnight
{
    /// Registers Blood Boil's effect-value row on `registry`; answers 1, the rows registered.
    uint32 RegisterBloodBoil(SpellHandlerRegistry& registry);

    /// What a disease adds: `unmodifiedBase` (the effect's value without the caster's modifiers) in the proportion
    /// 95 to 356.7, the value at level 85, plus 0.035 of `attackPower`, to the nearest whole number.
    int32 BloodBoilDiseaseBonus(int32 unmodifiedBase, float attackPower);
}

#endif
