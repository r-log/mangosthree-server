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

#ifndef MANGOSSERVER_SPELLS_CLASSES_PALADIN_HOLY_WORDOFGLORY_H
#define MANGOSSERVER_SPELLS_CLASSES_PALADIN_HOLY_WORDOFGLORY_H

#include "spells/classes/paladin/Paladin.h"

/**
 * @file WordOfGlory.h
 * @brief Word of Glory (85673, Holy): the leaves of WordOfGlory.cpp.
 *
 * Word of Glory spends all the paladin's Holy Power to heal a friend (effect 0, a direct heal) and, with Glyph of the
 * Long Word (93466), to heal him over 6 s as well (effect 1, a periodic heal every 2 s). The client's text reads "heal
 * a friendly target for ((m1+M1)/2)+0.198*AP, plus (m1+M1)/2 over 6 sec per charge of Holy Power": the heal is one
 * charge's value for each Holy Power the cast spent (the power its cost took, 3 under Divine Purpose), and each charge
 * adds 0.198 of the caster's attack power. The glyph's own text, "heals for 50% less up front, but an additional 50%
 * healing over 6 sec", is its two effects: the -50% on effect 0 is a spell modifier of the engine's, and the heal over
 * time stands only while the glyph does (a pre-hit row takes effect 1 off a cast made without it).
 *
 * The attack power part of the heal over time, which the text does not name, is not built.
 */

namespace Paladin
{
    /// The share of the caster's attack power each charge of Word of Glory heals for: the text of 85673, "0.198*AP".
    inline constexpr float WORD_OF_GLORY_ATTACK_POWER_SHARE = 0.198f;

    /// Registers Word of Glory's effect-value row (85673) and pre-hit row (85673) on `registry`; answers 2, the rows
    /// registered.
    uint32 RegisterWordOfGlory(SpellHandlerRegistry& registry);

    /// The charges a cast of Word of Glory heals for: the Holy Power it spent, and at least one (a cast that took no
    /// power, a triggered one, heals one charge's worth).
    uint32 WordOfGloryCharges(uint32 usedHolyPower);

    /// The direct heal of a cast that spent `usedHolyPower`: each charge heals `value` (the effect's value for one
    /// charge) and `WORD_OF_GLORY_ATTACK_POWER_SHARE` of `attackPower`; the total is truncated to a whole number.
    int32 WordOfGloryHeal(int32 value, float attackPower, uint32 usedHolyPower);

    /// The amount of the heal over time of a cast that spent `usedHolyPower`: `value` (the effect's value for one
    /// charge) times the charges.
    int32 WordOfGloryOverTime(int32 value, uint32 usedHolyPower);
}

#endif
