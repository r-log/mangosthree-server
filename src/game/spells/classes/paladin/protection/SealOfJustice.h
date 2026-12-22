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

#ifndef MANGOSSERVER_SPELLS_CLASSES_PALADIN_PROTECTION_SEALOFJUSTICE_H
#define MANGOSSERVER_SPELLS_CLASSES_PALADIN_PROTECTION_SEALOFJUSTICE_H

#include "spells/classes/paladin/Paladin.h"

/**
 * @file SealOfJustice.h
 * @brief Seal of Justice (20164) and its strike (20170): the leaves of SealOfJustice.cpp.
 *
 * SealOfJustice.cpp registers an on-proc row on 20164 and an effect-value row on 20170. Each attack the seal strikes
 * with (Paladin::IsSealTriggerAttack) casts the strike at the victim, which slows his run and deals Holy damage. The
 * client's text of 20164 reads "deal $MWS*(0.005*$AP+0.01*$SPH) additional Holy damage"; the strike's own effect holds
 * 1 and no spell power share, so the value row gives the damage its worth. With Seals of Command on the paladin each
 * such attack also casts the talent's strike (Paladin::StrikeSealsOfCommand) after the seal's own.
 */

namespace Paladin
{
    /// Registers Seal of Justice's two rows on `registry` (the on-proc row of 20164, the effect-value row of 20170);
    /// answers 2, the rows registered.
    uint32 RegisterSealOfJustice(SpellHandlerRegistry& registry);

    /// The damage of the strike: the weapon's speed in seconds (`weaponSpeedMs`, its unhasted base) times 0.005 of the
    /// attack power plus 0.01 of the spell power (the shares of the client's text of 20164), the whole number below;
    /// `spellPower` below 0 counts as 0.
    int32 SealOfJusticeDamage(uint32 weaponSpeedMs, float attackPower, int32 spellPower);
}

#endif
