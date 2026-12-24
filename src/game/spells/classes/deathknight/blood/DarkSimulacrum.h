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

#ifndef MANGOSSERVER_SPELLS_CLASSES_DEATHKNIGHT_DARKSIMULACRUM_H
#define MANGOSSERVER_SPELLS_CLASSES_DEATHKNIGHT_DARKSIMULACRUM_H

#include "spells/classes/deathknight/DeathKnight.h"

/**
 * @file DarkSimulacrum.h
 * @brief Dark Simulacrum: the ids and leaves of DarkSimulacrum.cpp.
 *
 * Dark Simulacrum (77606) is a ward on an enemy with one charge: the next spell it finishes casting that costs mana is
 * copied to the death knight, whether that spell then hits or not. The copy is the buff 77616 on the knight, whose
 * action bar override (its amount is the copied spell's id) makes the client's cast of 77606 the cast of that spell,
 * once. A `spell_proc_event` row makes the ward answer the end of a cast only. DarkSimulacrum.cpp registers a proc
 * check, which keeps the charge for every other event (a triggered spell, no mana cost, a summoned pet or totem, or a
 * creature's spell the ward cannot absorb), and the proc, which casts 77616 on the knight with the copied spell's id as
 * its amount.
 */

namespace DeathKnight
{
    /// Registers the check-proc and on-proc rows of the ward on `registry`; answers 2, the rows registered.
    uint32 RegisterDarkSimulacrum(SpellHandlerRegistry& registry);

    /// The ward on the enemy, and the buff the knight takes when it procs.
    uint32 const DARK_SIMULACRUM = 77606;
    uint32 const DARK_SIMULACRUM_COPY = 77616;

    /// Whether the ward copies a spell: it spends mana (`powerType` mana with a flat or a percent cost), and a
    /// creature's spell is harmful, reflectable and kills nobody outright.
    bool DarkSimulacrumCopies(uint32 powerType, uint32 manaCost, uint32 manaCostPct, bool creature, bool positive,
                              bool reflectable, bool instantKill);

    /// Whether a spell with this effect may be copied: not when it brings a pet or puts down a totem (`summonTitle` is
    /// the SummonProperties title of a summon effect, 0 for any other effect).
    bool DarkSimulacrumCopiesEffect(uint32 effect, uint32 summonTitle);
}

#endif
