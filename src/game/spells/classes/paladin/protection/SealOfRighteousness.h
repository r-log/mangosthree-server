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

#ifndef MANGOSSERVER_SPELLS_CLASSES_PALADIN_PROTECTION_SEALOFRIGHTEOUSNESS_H
#define MANGOSSERVER_SPELLS_CLASSES_PALADIN_PROTECTION_SEALOFRIGHTEOUSNESS_H

#include "spells/classes/paladin/Paladin.h"

/**
 * @file SealOfRighteousness.h
 * @brief Seal of Righteousness (20154) and its strike (25742): the leaves of SealOfRighteousness.cpp.
 *
 * SealOfRighteousness.cpp registers an on-proc row on 20154. Of the events the row lets through, an attack of the
 * shared list of the seals (Paladin::IsSealTriggerAttack) or a hit of Divine Storm casts the strike (25742: one Holy
 * damage effect with no spell power share of its own) at the victim, and any other event fails the proc. The strike
 * has the damage the client's text of 20154 gives, "$MWS*(0.011*$AP+0.022*$SPH)", reckoned as one product: no
 * whole number is taken of the attack power and spell power part before the weapon's speed multiplies it. A paladin
 * who holds Seals of Command (85126) casts 101423 in its place, the same Holy damage on every enemy within 8 yards of
 * him (the talent's text: "your Seal of Righteousness now hits all enemy targets within melee range"). Each enemy that
 * area strike hits then takes the talent's own strike (20424), cast by a second row, an after-hit row on 101423, so
 * that one attack of one victim gives each enemy in range one seal strike and one strike of the talent. A hit of
 * Divine Storm, which strikes each enemy of its own as an event of its own, takes the strike of one (25742) with or
 * without the talent, and the talent's strike (Paladin::StrikeSealsOfCommand) at that enemy: N enemies hit are N seal
 * strikes, not N times N. No seal strike and no strike of the talent starts a proc: they are cast triggered by an
 * aura.
 */

namespace Paladin
{
    /// Registers Seal of Righteousness' on-proc row and the after-hit row of the area strike on `registry`; answers 2,
    /// the rows registered.
    uint32 RegisterSealOfRighteousness(SpellHandlerRegistry& registry);

    /// The spell the seal casts at the victim: 101423, the strike that hits every enemy within 8 yards of the paladin,
    /// for a paladin who holds Seals of Command (`sealsOfCommand`) and whose event is no hit of Divine Storm
    /// (`divineStorm`); 25742, the strike of the one victim, for any other.
    uint32 SealOfRighteousnessStrike(bool sealsOfCommand, bool divineStorm);

    /// The damage of the strike: the weapon's speed in seconds (`weaponSpeedMs`, its unhasted base) times 0.011 of the
    /// attack power plus 0.022 of the spell power (the shares of the client's text of 20154), the whole number below;
    /// `spellPower` below 0 counts as 0.
    int32 SealOfRighteousnessDamage(uint32 weaponSpeedMs, float attackPower, int32 spellPower);
}

#endif
