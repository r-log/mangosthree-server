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

#ifndef MANGOSSERVER_SPELLS_CLASSES_SHAMAN_ELEMENTAL_FULMINATION_H
#define MANGOSSERVER_SPELLS_CLASSES_SHAMAN_ELEMENTAL_FULMINATION_H

#include "spells/classes/shaman/Shaman.h"

/**
 * @file Fulmination.h
 * @brief Fulmination (88766): the Lightning Shield charges an Earth Shock spends: the leaves of Fulmination.cpp.
 *
 * The talent's text: "When you have more than 3 Lightning Shield charges active, your Earth Shock spell will consume
 * any surplus charges, instantly dealing their total damage to the enemy target." Fulmination.cpp registers an after-hit
 * row on Earth Shock (8042): while the shaman holds the talent and a Lightning Shield (324) with more than 3 charges, the
 * surplus charges (at most 6, the shield's 9 less the 3 it keeps) become one Nature hit of Fulmination (88767) at the
 * target, worth as many shield orbs as there are surplus charges, and the shield keeps 3. An orb is the hit the shield's
 * own spell (26364) makes at the shaman's spell power now: its scaled base plus its bonus coefficient (0.267) times his
 * Nature spell power. The hit is cast as a proc of the shield's aura, so it starts no procs of its own (a crit of it gives
 * no Clearcasting); its cast reckons the shaman's percent modifiers once and rolls one crit for the whole amount.
 */

namespace Shaman
{
    /// Registers the after-hit row of Earth Shock (8042) on `registry`; answers 1, the rows registered.
    uint32 RegisterFulmination(SpellHandlerRegistry& registry);

    /// The charges Fulmination spends of a Lightning Shield holding `charges`: those above the `kept` it keeps
    /// (Fulmination's first effect, 3), at most `most` less `kept` (`most` is Rolling Thunder's cap, 9: 6 at most); 0 for
    /// `kept` or fewer, and 0 when the data gave no `kept` or a `most` not above it.
    uint32 FulminationSurplus(uint32 charges, uint32 kept, uint32 most);

    /// The damage of `surplus` charges at `orb` damage an orb: their product; 0 for no charge or an orb of 0 or less,
    /// and the most an amount holds for a product beyond it.
    int32 FulminationDamage(uint32 surplus, int32 orb);
}

#endif
