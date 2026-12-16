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

#ifndef MANGOSSERVER_SPELLS_CLASSES_WARRIOR_VICTORYRUSH_H
#define MANGOSSERVER_SPELLS_CLASSES_WARRIOR_VICTORYRUSH_H

#include "spells/classes/warrior/Warrior.h"

/**
 * @file VictoryRush.h
 * @brief Victory Rush's damage and the state it uses up: the leaf of VictoryRush.cpp.
 *
 * Victory Rush (34428) holds 56 in its first effect, the percent of attack power the client's text names
 * ("$AP*$m1/100"). VictoryRush.cpp registers two rows: the effect-value row of 34428 at its first and third effects,
 * and an after-cast row that takes both Victorious buffs (32216 and Impending Victory's 82368) off the caster when the
 * cast is over, as the retail 4.3.4 sniff shows, whether or not the strike landed; the one exception is a 32216 that
 * the cast's own killing blow has just put on (its remaining time still equals its full length, the world's ticks run
 * none inside the cast), which stays. At the first effect the value
 * becomes that percent of the caster's attack power, raised by his War Academy rank's percent (84570, 84571, 84572: 5,
 * 10, 15, read from the client's data; the ranks' own class mask does not reach Victory Rush), and the aura state
 * Victory Rush needs (Victorious, 32216) is cleared, as the cast spends it. The cast's refusal without the state is the
 * spell's own data, and so is the heal (the third effect's 20 percent, 30 with Glyph of Victory Rush, whose modifier
 * the engine applies before the row) except after Impending Victory: the row of the third effect scales the value it
 * is handed by that talent's first effect (5) over the spell's own 20 while the caster holds the Victorious the talent
 * casts (82368) and not the one a kill gives (32216), so 20 gives 5 and 30 with the glyph gives 7 (the engine's
 * whole-number percent), which VictoryRushHealPercent reckons. The heal reads the buffs when it is valued, before the
 * after-cast row runs.
 */

namespace Warrior
{
    /// Registers Victory Rush's two rows on `registry`, the effect-value row and the after-cast row; answers 2,
    /// the rows registered.
    uint32 RegisterVictoryRush(SpellHandlerRegistry& registry);

    /// Victory Rush.
    uint32 const VICTORY_RUSH = 34428;

    /// The first effect's value for the spell's `percent` at `attackPower`: that percent of it, the fraction cut off.
    int32 VictoryRushValue(int32 percent, float attackPower);

    /// `value` raised by War Academy's `percent`: (100 + percent) / 100 of it, the fraction cut off; `value` for 0.
    int32 WarAcademyValue(int32 value, int32 percent);

    /// The Victorious a kill gives, and the aura state Victory Rush needs with it.
    uint32 const VICTORIOUS = 32216;

    /// The heal's percent of maximum health: `value` (the spell's own `own`, 20, as the engine's modifiers have left
    /// it) times `impendingPercent` (Impending Victory's first effect) over `own`, the fraction cut off, while the
    /// caster holds the Victorious of Impending Victory (`impendingHeld`) and not the one a kill gives
    /// (`victoriousHeld`), when both percents are above 0; else `value`.
    int32 VictoryRushHealPercent(int32 value, int32 own, bool impendingHeld, bool victoriousHeld, int32 impendingPercent);
}

#endif
