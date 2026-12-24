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

#ifndef MANGOSSERVER_SPELLS_CLASSES_MAGE_ARCANE_TORMENTTHEWEAK_H
#define MANGOSSERVER_SPELLS_CLASSES_MAGE_ARCANE_TORMENTTHEWEAK_H

#include "spells/classes/mage/Mage.h"

/**
 * @file TormentTheWeak.h
 * @brief The leaves TormentTheWeak.cpp defines for the files and tests that call them.
 */

namespace Mage
{
    /// Whether an aura of `auraType` whose amount is `amount` snares or slows the unit it is on, for Torment the Weak:
    /// a negative amount of a movement-speed slow (SPELL_AURA_MOD_DECREASE_SPEED), of an attack-speed aura
    /// (SPELL_AURA_MOD_ATTACKSPEED, SPELL_AURA_MOD_ATTACKSPEED_2, SPELL_AURA_MOD_MELEE_HASTE, SPELL_AURA_MOD_RANGED_HASTE,
    /// SPELL_AURA_MOD_MELEE_RANGED_HASTE, SPELL_AURA_HASTE_RANGED, SPELL_AURA_MOD_MELEE_ATTACK_SPEED and
    /// SPELL_AURA_MOD_RANGED_ATTACK_SPEED), of a cast-speed aura (SPELL_AURA_MOD_CASTING_SPEED_NOT_STACK and
    /// SPELL_AURA_HASTE_SPELLS) or of an aura of all speeds (SPELL_AURA_HASTE_ALL and SPELL_AURA_SLOW_ALL). Defined in
    /// TormentTheWeak.cpp.
    bool CountsAsSlow(uint32 auraType, int32 amount);

    /// Whether `unit` holds an aura that CountsAsSlow: the most negative amount of each of those aura types on it. A
    /// negative melee attack speed aura (SPELL_AURA_MOD_MELEE_ATTACK_SPEED) whose holder holds a melee haste aura of
    /// the same amount, positive, is no slow: Runic Corruption and Improved Blood Presence carry that pair, which
    /// leaves the swing as it was. Defined in TormentTheWeak.cpp.
    bool IsSnaredOrSlowed(Unit const& unit);

    /// Torment the Weak's multiplier on the damage of a spell of family `spellFamily` and school mask `schoolMask`:
    /// 1 + `percent` / 100 for a mage spell whose school mask holds Arcane at a target that is snared or slowed
    /// (`targetSlowed`), 1 otherwise or for a percent of 0 or less. Defined in TormentTheWeak.cpp.
    float TormentTheWeakMultiplier(int32 percent, uint32 spellFamily, uint32 schoolMask, bool targetSlowed);
}

#endif
