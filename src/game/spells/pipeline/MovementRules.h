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

#ifndef MANGOSSERVER_SPELLS_PIPELINE_MOVEMENTRULES_H
#define MANGOSSERVER_SPELLS_PIPELINE_MOVEMENTRULES_H

#include "Platform/Define.h"
#include "data/dbc/SharedDefines.h"

struct SpellEntry;
struct SpellInterruptsEntry;

/**
 * @file MovementRules.h
 * @brief Which spells a player's own movement keeps from beginning or ends, as the 4.3.4 client decides it.
 *
 * The client asks before it sends a cast, and ends a cast or a channel of its own when the player starts to move. It
 * reads the spell's SpellInterrupts row alone; an aura that lets the spell be cast on the move
 * (SPELL_AURA_ALLOW_CAST_WHILE_MOVING) is the caller's to ask for. `interrupts` is NULL for a spell with no row:
 * movement does nothing to it.
 */

namespace Spells
{
    /// Whether a unit with this movement word goes somewhere: ahead, back, aside, up, down or in a fall. A root, a turn
    /// and hanging in the air on a flying mount do not, unlike in movementFlagsMask.
    bool GoesSomewhere(uint32 movementFlags);

    /// Whether movement ends a cast of `spell` before it goes off: its row says so and it takes `castTime` ms, modifiers
    /// and haste applied, or gives an aura that ends as its holder moves or turns (Feign Death 5384). Auto-repeating
    /// shots have a rule of their own.
    bool MovementEndsCast(SpellEntry const& spell, SpellInterruptsEntry const* interrupts, uint32 castTime);

    /// Whether movement ends the channel of a spell.
    bool MovementEndsChannel(SpellInterruptsEntry const* interrupts);

    /// Whether `spell` does not begin while its caster moves: movement would end its cast or its channel, or turning
    /// its channel.
    bool MovementForbidsCast(SpellEntry const& spell, SpellInterruptsEntry const* interrupts, uint32 castTime);

    /// Why a player with this movement word does not begin `spell`, SPELL_CAST_OK when he does: moving
    /// (SPELL_FAILED_MOVING), falling (SPELL_FAILED_FALLING, for a spell whose row ends it in a fall), or standing, for
    /// a channel that is begun on the move (SPELL_FAILED_BY_NOT_MOVING). One who flies on a mount counts as moving
    /// and falling (`flyingMount`). A spell aimed at the ground is not asked about falling or standing.
    SpellCastResult MovementCastRefusal(SpellEntry const& spell, SpellInterruptsEntry const* interrupts, uint32 castTime,
                                        uint32 movementFlags, bool flyingMount);
}

#endif
