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

#ifndef MANGOSSERVER_SPELLS_CLASSES_PALADIN_RETRIBUTION_EYEFORANEYE_H
#define MANGOSSERVER_SPELLS_CLASSES_PALADIN_RETRIBUTION_EYEFORANEYE_H

#include "spells/classes/paladin/Paladin.h"

/**
 * @file EyeForAnEye.h
 * @brief Eye for an Eye (the Retribution talent, ranks 9799 and 25988): the leaves of EyeForAnEye.cpp.
 *
 * EyeForAnEye.cpp registers an on-proc row on each rank. The talent's text in the 4.3.4 client data reads "All magic
 * attacks against you have a chance to cause some percent of the damage taken back to the attacker as well": the proc
 * mask of both ranks is a harmful magic hit taken (0x20000, no periodic damage), 20 percent at rank 1 and 40 at
 * rank 2, with no cooldown, and the aura's first effect holds the 30. The row casts 25997 at the attacker for that
 * percent of the damage taken, at most half the paladin's maximum health. Rank 1's first effect is a dummy aura and
 * rank 2's a proc-trigger aura with no trigger spell, so one row on each reaches the same body: the on-proc hook comes
 * before the aura type's own handler. A check-proc row on each rank refuses a hit by a spell that is not of the magic
 * damage class: the proc mask alone lets a spell of no damage class through.
 */

namespace Paladin
{
    /// Registers Eye for an Eye's on-proc and check-proc rows (9799 and 25988) on `registry`; answers 4, the rows
    /// registered.
    uint32 RegisterEyeForAnEye(SpellHandlerRegistry& registry);

    /// The base points of Eye for an Eye's hit: `percent` percent of `damage` (the damage the paladin took), cut to a
    /// whole number, at most half of `maxHealth`. 0 for a damage or a percent of 0 or less.
    int32 EyeForAnEyeDamage(uint32 damage, int32 percent, uint32 maxHealth);
}

#endif
