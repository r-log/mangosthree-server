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

#ifndef MANGOSSERVER_SPELLS_CLASSES_WARRIOR_SECONDWIND_H
#define MANGOSSERVER_SPELLS_CLASSES_WARRIOR_SECONDWIND_H

#include "spells/classes/warrior/Warrior.h"

/**
 * @file SecondWind.h
 * @brief Second Wind: the leaves of SecondWind.cpp.
 *
 * The 4.3.4 client's texts of Second Wind (29834, 29838) read "Whenever you are struck by a Stun or Immobilize effect
 * you generate $/10;29841o1 Rage and $29841s2% of your total health over $29841d": the rank's buff is the spell the text
 * names (29841, 29842), a periodic energize (the rage) beside a periodic heal whose effect holds 2 or 5, the percent of
 * the maximum health the buff heals in all. SecondWind.cpp registers the on-proc rows of the two ranks and of 42770, the
 * aura Dragonflayer Ironhelm holds (the buff is cast when a stun or an immobilize lands on him; 42770 casts 42771, a
 * percent heal that needs no amount row) and the amount rows of the two buffs (a tick is the percent of his maximum
 * health over the buff's ticks, then the caster's DoT operation once: the buffs' damage class is none, so Field Dressing's
 * +20% reaches the heal only there).
 */

namespace Warrior
{
    /// Registers the rows of the ranks and of the two buffs on `registry`; answers the rows registered.
    uint32 RegisterSecondWind(SpellHandlerRegistry& registry);

    /// The buff rank `rankSpellId` (29834, 29838, 42770) casts, from the texts: 29841, 29842 and 42771; 0 for any other
    /// spell.
    uint32 SecondWindBuff(uint32 rankSpellId);

    /// Whether an event whose spell holds the mechanics `mechanicMask` (GetAllSpellMechanicMask) is a stun or an
    /// immobilize, the two effects Second Wind answers.
    bool SecondWindAnswers(uint32 mechanicMask);

    /// One tick of the heal: `percent` of `maxHealth` over `ticks`, the fraction cut off; 0 for no ticks and for a
    /// percent of 0 or less.
    int32 SecondWindTick(uint32 maxHealth, int32 percent, uint32 ticks);
}

#endif
