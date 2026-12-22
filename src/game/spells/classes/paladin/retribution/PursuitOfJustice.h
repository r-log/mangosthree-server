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

#ifndef MANGOSSERVER_SPELLS_CLASSES_PALADIN_RETRIBUTION_PURSUITOFJUSTICE_H
#define MANGOSSERVER_SPELLS_CLASSES_PALADIN_RETRIBUTION_PURSUITOFJUSTICE_H

#include "spells/classes/paladin/Paladin.h"

/**
 * @file PursuitOfJustice.h
 * @brief Pursuit of Justice (the Retribution talent, ranks 26022 and 26023): the leaves of PursuitOfJustice.cpp.
 *
 * PursuitOfJustice.cpp registers an on-proc row on each rank. The talent's text reads "You have a chance to gain a
 * charge of Holy Power when struck by a Stun, Fear or Immobilize effect. In addition, increases your movement and
 * mounted movement speed": the three effects of the talent are its speeds (movement, mounted and flight), and the proc
 * is the gain. The aura reaches the row once for each effect; the first effect runs the gain and the other two answer
 * a failed proc, so one event gives one gain. The world database's row 26022 lets a stun, fear or root that deals no
 * damage reach the proc; the row casts 89024 at the paladin when the event's spell holds the mechanic of one of the
 * three. A freeze (mechanic 13) is none: a Freezing Trap gives nothing. 89024 gives the Holy Power and starts the
 * 8 seconds (the server's aura 32733) that it and Blessed Life's 89023 both name as the caster aura that refuses
 * them, so the limit is the data's own and is shared.
 */

namespace Paladin
{
    /// Registers Pursuit of Justice's on-proc rows (26022 and 26023) on `registry`; answers 2, the rows registered.
    uint32 RegisterPursuitOfJustice(SpellHandlerRegistry& registry);

    /// Whether a spell whose mechanics are the bits of `mechanicMask` (bit n - 1 for mechanic n, as
    /// GetAllSpellMechanicMask answers: the spell's own and every effect's) is a stun (mechanic 12), a fear (5) or a
    /// root, the talent's "Immobilize" (7). A freeze (13) and every other mechanic are none; a spell that holds one of
    /// the three beside another mechanic is a stun, fear or root.
    bool PursuitOfJusticeStruck(uint32 mechanicMask);
}

#endif
