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

#ifndef MANGOSSERVER_SPELLS_CLASSES_DRUID_FERAL_FERALAGGRESSION_H
#define MANGOSSERVER_SPELLS_CLASSES_DRUID_FERAL_FERALAGGRESSION_H

#include "spells/classes/druid/Druid.h"

/**
 * @file FeralAggression.h
 * @brief Feral Aggression (16858, 16859): Faerie Fire (Feral) (16857) puts on 2 or 3 stacks of Faerie Fire (91565) in
 * one cast. The talent's class mask and text name that spell alone; its bonus to Ferocious Bite is a spell modifier.
 * The same row casts the spell's damage (60089) for every druid outside Cat Form, talent or not.
 */

namespace Druid
{
    /// The row of 16857; answers 1.
    uint32 RegisterFeralAggression(SpellHandlerRegistry& registry);

    /// The stacks on the target after a cast that found `before` of them and puts on `perCast` (at least 1); never
    /// more than Faerie Fire's 3.
    uint32 FaerieFireStacks(uint32 before, int32 perCast);
}

#endif
