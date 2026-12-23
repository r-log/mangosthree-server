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

#ifndef MANGOSSERVER_SPELLS_CLASSES_SHAMAN_ENHANCEMENT_WINDFURYWEAPON_H
#define MANGOSSERVER_SPELLS_CLASSES_SHAMAN_ENHANCEMENT_WINDFURYWEAPON_H

#include "spells/classes/shaman/Shaman.h"
#include "data/dbc/SharedDefines.h"

/**
 * @file WindfuryWeapon.h
 * @brief Windfury Weapon (8232, equip spell 33757): the extra attacks of a proc: the leaves of WindfuryWeapon.cpp.
 *
 * WindfuryWeapon.cpp registers an on-proc row on 33757 effect 0, the row the legacy dummy-proc site held for it. The
 * 4.3.4 client's text of 8232 reads "each hit has a 33757 chance of triggering three extra attacks with $s2 bonus
 * attack power": three attacks (patch 4.0.6, up from two), and effect 1's scaled value (10.0 x the level's scaling of
 * class -1, 4,430 at level 85) is the bonus. Each attack is Windfury Attack, 25504 for the main hand and 33750 for the
 * off hand, for the weapon damage and the bonus as damage of the hand's swing time.
 */

namespace Shaman
{
    /// Registers Windfury Weapon's on-proc row on `registry`; answers 1, the rows registered.
    uint32 RegisterWindfuryWeapon(SpellHandlerRegistry& registry);

    /// The extra attacks of one proc: three (8232's text; two before patch 4.0.6).
    uint32 WindfuryAttackCount();

    /// The bonus damage of one extra attack of a hand whose swing takes `attackTimeMs`: `bonusAttackPower` over 14,
    /// times the swing time in seconds, rounded down. The off hand's half is the engine's: Spell::EffectWeaponDmg
    /// multiplies the bonus by the hand's damage percent, 0.5 for the off hand.
    int32 WindfuryBonusDamage(int32 bonusAttackPower, uint32 attackTimeMs);

    /// The spell of one extra attack: Windfury Attack, 33750 for the off hand and 25504 for the main hand.
    uint32 WindfuryAttackSpell(bool offHand);

    /// The hand a swing of a proc event came from: the off hand for an event with the off-hand hit flag, else the main
    /// hand.
    WeaponAttackType WindfuryHand(uint32 procFlag);
}

#endif
