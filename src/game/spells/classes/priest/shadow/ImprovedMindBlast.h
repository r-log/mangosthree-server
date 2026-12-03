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

#ifndef MANGOSSERVER_SPELLS_CLASSES_PRIEST_IMPROVEDMINDBLAST_H
#define MANGOSSERVER_SPELLS_CLASSES_PRIEST_IMPROVEDMINDBLAST_H

#include "spells/classes/priest/Priest.h"

/**
 * @file ImprovedMindBlast.h
 * @brief Improved Mind Blast (15273, 15312, 15313): the chance that Mind Blast cast in Shadowform casts Mind Trauma:
 * the row of ImprovedMindBlast.cpp.
 *
 * ImprovedMindBlast.cpp registers one effect-value row on Mind Blast (8092), at its first effect, before the damage: a
 * caster in Shadowform who holds a rank of the talent rolls the rank's effect 1 percent (33, 66, 100) and, on a pass,
 * casts Mind Trauma (48301) at the target, triggered. A target that is dead, or none, leaves the cast as it was.
 */

namespace Priest
{
    /// The percent chance that Mind Blast's first effect at `target` casts Mind Trauma: the effect 1 of the rank of
    /// Improved Mind Blast `caster` holds (33, 66, 100) when `index` is the first effect, `target` is a living unit
    /// and `caster` is in Shadowform; 0 for any other effect, no target, a dead one, a caster out of Shadowform, one
    /// who holds no rank, and a rank the spell store lacks.
    int32 MindTraumaChance(Unit const& caster, Unit const* target, SpellEffectIndex index);

    /// Registers Mind Blast's effect-value row on `registry`; answers 1, the rows registered.
    uint32 RegisterImprovedMindBlast(SpellHandlerRegistry& registry);
}

#endif
