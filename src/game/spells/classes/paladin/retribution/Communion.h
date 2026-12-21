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

#ifndef MANGOSSERVER_SPELLS_CLASSES_PALADIN_RETRIBUTION_COMMUNION_H
#define MANGOSSERVER_SPELLS_CLASSES_PALADIN_RETRIBUTION_COMMUNION_H

#include "spells/classes/paladin/Paladin.h"

/**
 * @file Communion.h
 * @brief Communion (31876, Retribution): the leaves of Communion.cpp.
 *
 * The talent's text reads "Your auras increase your party and raid's damage dealt by 3%, and your own damage is
 * increased by an additional 2% at all times. In addition, your Judgement causes Replenishment." The two damage parts
 * are the talent's own modifier auras (its second effect adds 3 to the overflow aura 63531, which carries the raid's
 * damage percent, and its third effect is the paladin's own 2 percent), and need no script. Replenishment is the part
 * a script gives: Judgement's cast-end row calls Paladin::CommunionAfter, which casts 57669 at the paladin when he
 * holds 31876; the spell fills his party or raid (its target is the area around the caster for the raid, up to ten
 * members by lowest mana), and gives each one percent of the maximum mana for each ten seconds of its 15.
 */

namespace Paladin
{
    /// Communion has no row of its own: Judgement's cast-end row calls Paladin::CommunionAfter. Answers 0, the rows
    /// registered.
    uint32 RegisterCommunion(SpellHandlerRegistry& registry);
}

#endif
