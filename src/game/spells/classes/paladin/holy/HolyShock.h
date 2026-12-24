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

#ifndef MANGOSSERVER_SPELLS_CLASSES_PALADIN_HOLY_HOLYSHOCK_H
#define MANGOSSERVER_SPELLS_CLASSES_PALADIN_HOLY_HOLYSHOCK_H

#include "spells/classes/paladin/Paladin.h"

/**
 * @file HolyShock.h
 * @brief Holy Shock (20473, Holy): the leaves of HolyShock.cpp.
 *
 * Holy Shock's one effect is a dummy; its cast sends the spell on at the unit it was aimed at: the heal 25914 at a
 * friend, the damage 25912 at an enemy (the dummy-effect row, which casts it triggered by Holy Shock). Both of them
 * carry a second effect that gives the paladin one Holy Power, aimed at the caster and so never a miss of its own.
 * 25912's effect-value row takes the point away when the strike's own effect was not reached, which is when it
 * missed: the first effect writes the cast's word, and the energize reads it (since 4.0.6 a Holy Shock that misses
 * gives no Holy Power). The after-cast row on 20473 is the only one of the spell: it calls the leaves of the talents
 * that read the finished cast (SpendDaybreak, Daybreak.h).
 */

namespace Paladin
{
    /// The damage Holy Shock casts at an enemy.
    inline constexpr uint32 HOLY_SHOCK_STRIKE = 25912;

    /// The heal Holy Shock casts at a friend.
    inline constexpr uint32 HOLY_SHOCK_HEAL = 25914;

    /// What the energize of the strike holds when the strike's own effect was reached (`hitWord` 1: the unit was hit)
    /// or not (0: it missed): `value` for a hit and -1 for a miss, which Spell::EffectEnergize drops.
    int32 HolyShockPowerValue(int32 value, int32 hitWord);

    /// The spell Holy Shock casts at a unit: HOLY_SHOCK_HEAL for a friend, HOLY_SHOCK_STRIKE for any other.
    uint32 HolyShockSpellAt(bool friendly);

    /// Registers Holy Shock's dummy-effect row (20473), effect-value row (25912) and after-cast row (20473) on
    /// `registry`; answers 3, the rows registered.
    uint32 RegisterHolyShock(SpellHandlerRegistry& registry);
}

#endif
