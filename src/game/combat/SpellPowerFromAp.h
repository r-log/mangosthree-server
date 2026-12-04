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

#ifndef MANGOSSERVER_COMBAT_SPELLPOWERFROMAP_H
#define MANGOSSERVER_COMBAT_SPELLPOWERFROMAP_H

#include "Platform/Define.h"

/**
 * The spell power an "override spell power by attack power" aura (aura 366) gives, as a leaf with no unit.
 *
 * The 4.3.4 text of Mental Quickness (30814) says "your spell power is equal to 55% of your attack power": the spell
 * power is the percent of the attack power, not the attack power with the percent added to it. 30814 is the only spell
 * of the client data that holds aura 366 (SpellEffect.dbc, scan of every row): effect 0, 55 percent, misc value 126.
 */
namespace Combat
{
    /**
     * @brief The spell power a percent of the attack power gives.
     *
     * @param attackPower The holder's total attack power (Unit::GetTotalAttackPowerValue).
     * @param percent The aura's amount, the percent of the attack power the spell power equals.
     * @return attackPower * percent / 100, cut toward zero.
     */
    inline int32 SpellPowerFromAttackPower(float attackPower, int32 percent)
    {
        return int32(attackPower * percent / 100.0f);
    }
}

#endif // MANGOSSERVER_COMBAT_SPELLPOWERFROMAP_H
