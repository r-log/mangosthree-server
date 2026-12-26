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

#ifndef MANGOSSERVER_SPELLS_CLASSES_DRUID_BERSERKBEAR_H
#define MANGOSSERVER_SPELLS_CLASSES_DRUID_BERSERKBEAR_H

#include "spells/classes/druid/Druid.h"

/**
 * @file BerserkBear.h
 * @brief Berserk's (50334) Bear Form part: what BerserkBear.cpp registers.
 *
 * Each damage tick of the Lacerate (33745) of a druid who knows Berserk, whether it is up or not, has a chance to give
 * 93622: Mangle (Bear) (33878) is ready at once and costs no rage, for one Mangle within 5 s. A cast of Berserk also
 * gives its second aura (58923).
 */

namespace Druid
{
    /// The chance of a Lacerate tick to give 93622, in percent. The client holds no number (its text names a third
    /// effect of 50334 that its data lacks); 50 is what the guides of the time read off the tooltip.
    constexpr float MANGLE_RESET_CHANCE = 50.0f;

    /// Registers the rows of 33745, 93622 and 50334 on `registry`; answers 4, the rows registered.
    uint32 RegisterBerserkBear(SpellHandlerRegistry& registry);
}

#endif
