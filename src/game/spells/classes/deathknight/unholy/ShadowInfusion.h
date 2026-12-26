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

#ifndef MANGOSSERVER_SPELLS_CLASSES_DEATHKNIGHT_SHADOWINFUSION_H
#define MANGOSSERVER_SPELLS_CLASSES_DEATHKNIGHT_SHADOWINFUSION_H

#include "spells/classes/deathknight/DeathKnight.h"

class Pet;

/**
 * @file ShadowInfusion.h
 * @brief Shadow Infusion: the ids and leaves of ShadowInfusion.cpp.
 *
 * A Death Coil of a knight with the talent (48965, 49571, 49572) that lands on an enemy, or heals his permanent
 * ghoul, puts a stack of Shadow Infusion (91342) on that ghoul, by the talent's chance. At five stacks the knight gets
 * the aura (93426) that lights Dark Transformation. It goes when the stacks are removed; a ghoul put away loses them
 * without that removal, so the aura's own tick, each second, ends it too when the ghoul does not hold five stacks. A
 * transformed ghoul takes no new stack.
 */

namespace DeathKnight
{
    /// Registers the talent's check and proc rows, the stacks' removal row and the knight aura's tick row; answers 8,
    /// the rows.
    uint32 RegisterShadowInfusion(SpellHandlerRegistry& registry);

    /// The talent's ranks, the stacks on the ghoul and the knight's aura at five of them.
    uint32 const SHADOW_INFUSION_RANKS[] = { 48965, 49571, 49572 };
    uint32 const SHADOW_INFUSION = 91342;
    uint32 const DARK_TRANSFORMATION_READY = 93426;
    uint32 const SHADOW_INFUSION_MAX_STACKS = 5;

    /// The knight's living permanent ghoul; NULL when he has none (a ghoul that is a guardian is not one).
    Pet* PermanentGhoul(Unit const& knight);

    /// Whether an event of the talent's holder gives a stack: a hit, critical or not, with damage or an absorbed part
    /// (a target that turned immune in flight leaves neither), of Death Coil's damage (47632), or of its heal (47633)
    /// on his permanent ghoul (`atGhoul`). The coil as cast (47541) is no such event: it would count one coil twice.
    bool ShadowInfusionAnswers(uint32 spellId, uint32 procEx, uint32 damage, uint32 absorbed, bool atGhoul);
}

#endif
