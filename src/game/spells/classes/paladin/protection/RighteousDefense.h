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

#ifndef MANGOSSERVER_SPELLS_CLASSES_PALADIN_PROTECTION_RIGHTEOUSDEFENSE_H
#define MANGOSSERVER_SPELLS_CLASSES_PALADIN_PROTECTION_RIGHTEOUSDEFENSE_H

#include "spells/classes/paladin/Paladin.h"

/**
 * @file RighteousDefense.h
 * @brief Righteous Defense (31789, Protection): the leaf of RighteousDefense.cpp.
 *
 * The client's text reads "commanding up to 3 enemies attacking the target to attack the Paladin instead". The friend
 * is the cast's unit target, or the victim of a target that is neither friendly nor hostile; he (or his master) is in
 * the paladin's raid and is not the paladin, whom the spell cannot target (it excludes its caster). Effect 0 (dummy)
 * casts the taunt 31790, triggered, at each attacker it takes; the taunt ignores line of sight (its own attribute).
 * Effect 1 triggers 31980, a spell the client does not hold, so its target list is left empty.
 */

namespace Paladin
{
    /// Registers Righteous Defense's cast check, target and dummy-effect rows on `registry`; answers 3, the rows
    /// registered.
    uint32 RegisterRighteousDefense(SpellHandlerRegistry& registry);

    /// The attackers Righteous Defense takes of a friend who has `attackers` of them: all of three or fewer, else
    /// three.
    uint32 RighteousDefensePicks(size_t attackers);
}

#endif
