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

#ifndef MANGOSSERVER_SPELLS_CLASSES_WARLOCK_FELGUARD_H
#define MANGOSSERVER_SPELLS_CLASSES_WARLOCK_FELGUARD_H

#include "spells/classes/warlock/Warlock.h"

/**
 * @file Felguard.h
 * @brief The Felguard's Legion Strike (30213): the leaves of Felguard.cpp.
 *
 * The 4.3.4 client data's text of Legion Strike reads "A sweeping attack that does the Felguard's weapon damage plus
 * ${(($SP*0.50)*2)*0.264+$m2} divided among all targets within $A2 yards": the Felguard's weapon damage lands whole on
 * every enemy within 6 yards of it, and the added part, 0.264 of its attack power (the world's spell_bonus_data row of
 * 30213, the attack power the warlock's spell power gives it through its scaling passive) plus the second effect's flat
 * value, is divided among those targets, the spell's own target counted. The engine adds the attack power share and the
 * flat value of a weapon damage spell into one part, multiplies it by the weapon total percent and adds the weapon damage
 * (Spell::EffectWeaponDmg); Felguard.cpp registers a row of the weapon damage site on 30213 that writes the divisor of
 * that part, which the engine applies before the weapon damage is added. The six NPC spells of the same site divide the
 * whole of the final damage instead, and are not touched.
 *
 * Felstorm's tick (89753) carries the share of its own text, "(($SP*.50)*2)*0.231", where the text of Felstorm itself
 * (89751) reads 0.33: the tick's is taken, a difference of the client data the live check names. Neither is divided
 * among the targets by its text. Patch 4.0.3a took 10 percent off the healing the wounded target receives (effect 0 of
 * Legion Strike, aura 118, which the engine applies as it is).
 */

namespace Warlock
{
    /// Registers the Felguard's row on `registry`: the weapon damage site's row of 30213; answers 1, the rows registered.
    uint32 RegisterFelguard(SpellHandlerRegistry& registry);

    /// What Legion Strike's added part is divided by when `targets` enemies hold its second effect: the number of them,
    /// and 1 (no division) for none or one.
    float LegionStrikeDivisor(uint32 targets);

    /// Legion Strike's added part, `bonus` after the weapon total percent, for one of `targets` enemies: divided by
    /// LegionStrikeDivisor and cut to a whole number as the engine cuts it (a divisor of 1 or less leaves it).
    int32 LegionStrikeAddedPart(int32 bonus, uint32 targets);
}

#endif
