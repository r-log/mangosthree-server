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

#ifndef MANGOSSERVER_SPELLS_CLASSES_PALADIN_RETRIBUTION_INQUISITION_H
#define MANGOSSERVER_SPELLS_CLASSES_PALADIN_RETRIBUTION_INQUISITION_H

#include "spells/classes/paladin/Paladin.h"

/**
 * @file Inquisition.h
 * @brief Inquisition (84963, Retribution): the leaves of Inquisition.cpp.
 *
 * The client's text reads "Consumes all Holy Power to increase your Holy damage by 30%. Lasts 4 sec per charge of Holy
 * Power consumed." The percent is the spell's one aura effect and its duration for each Holy Power comes from the
 * engine (Spells::LastsPerHolyPower, the Holy Power the cast spent); Inquiry of Faith's third rank lengthens the base
 * duration by its +200 percent duration modifier (53382) before the Holy Power multiplies it.
 * Inquisition.cpp holds what a script gives, Divine Purpose: Inquisition is both a spender of it and one of the seven
 * attacks the talent names. A launch row takes the caster's Divine Purpose off as the cast goes off
 * (Paladin::SpendDivinePurpose; the engine reads the aura when the cost is taken, before the launch, so the cast went
 * free and counted 3), and an after-cast row rolls the talent (Paladin::RollDivinePurpose) after it. Inquisition is a
 * self cast: it has no enemy, so the roll is made for every cast that goes off.
 */

namespace Paladin
{
    /// Registers Inquisition's launch and after-cast rows (both on 84963) on `registry`; answers 2, the rows
    /// registered.
    uint32 RegisterInquisition(SpellHandlerRegistry& registry);
}

#endif
