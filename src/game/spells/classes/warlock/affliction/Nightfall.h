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

#ifndef MANGOSSERVER_SPELLS_CLASSES_WARLOCK_NIGHTFALL_H
#define MANGOSSERVER_SPELLS_CLASSES_WARLOCK_NIGHTFALL_H

#include "spells/classes/warlock/Warlock.h"

/**
 * @file Nightfall.h
 * @brief Nightfall (18094, 18095) and Glyph of Corruption (56218): the leaf of Nightfall.cpp.
 *
 * The client's text of Nightfall reads "Gives your Corruption and Drain Life spells a 2% chance to cause you to enter a
 * Shadow Trance state after damaging the opponent. The Shadow Trance state reduces the casting time of your next Shadow
 * Bolt spell by 100%", and the glyph gives the Corruption's tick the same state at 4% in the world's rows. All three
 * are dummy auras on the warlock, whose proc events the world names (the spells they proc from and their chances);
 * Nightfall.cpp registers the on-proc row of each: the warlock casts Shadow Trance (17941) at himself, triggered by the
 * aura.
 */

namespace Warlock
{
    /// Registers the on-proc rows of 18094, 18095 and 56218 on `registry`; answers 3, the rows registered.
    uint32 RegisterNightfall(SpellHandlerRegistry& registry);

    /// The buff a proc of the aura `auraSpellId` casts: Shadow Trance (17941) for Nightfall's two ranks (18094, 18095) and
    /// Glyph of Corruption (56218); 0 for any other aura.
    uint32 NightfallTrance(uint32 auraSpellId);
}

#endif
