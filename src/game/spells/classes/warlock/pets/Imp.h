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

#ifndef MANGOSSERVER_SPELLS_CLASSES_WARLOCK_IMP_H
#define MANGOSSERVER_SPELLS_CLASSES_WARLOCK_IMP_H

#include "spells/classes/warlock/Warlock.h"

/**
 * @file Imp.h
 * @brief The Imp's Firebolt (3110): the leaves of Imp.cpp.
 *
 * The client's text of Burning Embers reads "Your Soul Fire and your Imp's Firebolt cause a Burning Ember
 * damage-over-time effect on the target equal to $s1% of the damage done": the talent is the warlock's, but the hit is
 * the Imp's. The talent's aura holds no proc for it (the Imp's hit starts the Imp's procs, not its owner's), so
 * Imp.cpp registers one after-hit row on Firebolt, which runs once for each landed hit of it, the hit absorbed in full
 * included: when the Imp's owner holds a rank of Burning Embers, the warlock casts the ember at the Firebolt's target
 * himself, with the tick Warlock::EmberTickAfterHit reckons from the hit as it was dealt (after the target's reduction,
 * a crit in it). The cast is the warlock's own (Unit::CastCustomSpell from the owner, with no triggering spell or
 * aura), not the Imp's: an ember the Imp cast would be the Imp's, and a warlock's ember is one aura however it was
 * started.
 */

namespace Warlock
{
    /// Registers the Imp's row on `registry`: the after-hit row of Firebolt (3110); answers 1, the rows registered.
    uint32 RegisterImp(SpellHandlerRegistry& registry);
}

#endif
