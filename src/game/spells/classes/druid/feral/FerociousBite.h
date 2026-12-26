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

#ifndef MANGOSSERVER_SPELLS_CLASSES_DRUID_FERAL_FEROCIOUSBITE_H
#define MANGOSSERVER_SPELLS_CLASSES_DRUID_FERAL_FEROCIOUSBITE_H

#include "spells/classes/druid/Druid.h"

/**
 * @file FerociousBite.h
 * @brief Ferocious Bite (22568): its attack power share, its extra energy and the heal of Glyph of Ferocious Bite.
 */

namespace Druid
{
    /// The attack power share of a bite: 0.109 of the attack power for each combo point, rounded.
    int32 BiteAttackPowerPart(float attackPower, uint32 comboPoints);

    /// `value` grown by `extra` of the `most` energy a bite takes beyond its cost, up to double, rounded.
    int32 BiteWithExtraEnergy(int32 value, uint32 extra, uint32 most);

    /// The heal of the glyph in percent of maximum health: `percent` for each whole `step` of the energy used.
    int32 BiteHealPercent(uint32 energyUsed, int32 percent, int32 step);

    /// The effect-value and after-cast rows of Ferocious Bite; answers 2.
    uint32 RegisterFerociousBite(SpellHandlerRegistry& registry);
}

#endif
