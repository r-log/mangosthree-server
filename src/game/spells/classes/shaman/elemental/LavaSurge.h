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

#ifndef MANGOSSERVER_SPELLS_CLASSES_SHAMAN_ELEMENTAL_LAVASURGE_H
#define MANGOSSERVER_SPELLS_CLASSES_SHAMAN_ELEMENTAL_LAVASURGE_H

#include "spells/classes/shaman/Shaman.h"

/**
 * @file LavaSurge.h
 * @brief Lava Surge (77755, 77756): the Lava Burst reset a Flame Shock tick gives: the leaves of LavaSurge.cpp.
 *
 * The talent's text: "Gives your Flame Shock periodic damage ticks a 10 (20) percent chance to reset the cooldown of
 * your Lava Burst spell." The ranks are dummy auras with proc type 0x40000 (a periodic hit done) and the chance in the
 * client's data; the engine rolls it. LavaSurge.cpp registers a check-proc row and an on-proc row on both ranks. The
 * check-proc row only narrows (the aura's class mask is empty): it goes on to the engine's checks, answering Continue,
 * for a periodic event of the shaman's own Flame Shock (8050) and refuses every other event. The on-proc row ends Lava
 * Burst's (51505) cooldown whole and casts the notice "Lava Surge!" (77762, a dummy with no aura, the client's cue) at
 * the shaman, once for each proc.
 */

namespace Shaman
{
    /// Registers the two rows of each rank (77755, 77756) on `registry`; answers 4, the rows registered.
    uint32 RegisterLavaSurge(SpellHandlerRegistry& registry);

    /// Whether Lava Surge takes an event whose spell is `procSpell` (0 for none) and whose flags are `procFlag`: a
    /// periodic hit done (PROC_FLAG_ON_DO_PERIODIC) of Flame Shock (8050).
    bool LavaSurgeProcs(uint32 procSpell, uint32 procFlag);
}

#endif
