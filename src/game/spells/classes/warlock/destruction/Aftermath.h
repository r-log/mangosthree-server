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

#ifndef MANGOSSERVER_SPELLS_CLASSES_WARLOCK_AFTERMATH_H
#define MANGOSSERVER_SPELLS_CLASSES_WARLOCK_AFTERMATH_H

#include "spells/classes/warlock/Warlock.h"

/**
 * @file Aftermath.h
 * @brief Aftermath (85113, 85114): the leaves of Aftermath.cpp.
 *
 * The client's text of Aftermath reads "Your Rain of Fire has a $s2% chance to Stun targets for 2 sec., and your
 * Conflagrate has a $h% chance to daze the target for $18118d": the talent's aura holds the daze as its trigger spell
 * (18118, a 70 percent snare of 5 seconds) and its second effect, which has no effect type, holds the stun's percent (6
 * and 12); the stun is the spell 85387 (two seconds). The world's proc row (spell_proc_event, entry 85113, a higher rank
 * takes it) names Conflagrate and Rain of Fire and carries a chance of 100, so that the engine's own roll always passes
 * and the rolls are the script's. Aftermath.cpp registers one row, the on-proc row of both ranks at the aura's first
 * effect, which the engine reaches once for each hit of a spell the row names. A hit of Conflagrate rolls the daze at the
 * spell's own chance (50 and 100, the aura options' proc chance) and casts 18118 at the unit it hit; a hit of Rain of
 * Fire's tick (42223, which the engine lets start procs: TriggeredCastStartsProcs, spells/data/tables/ProcTables.h) rolls the stun at the second
 * effect's value for each target it hits and casts 85387 at that target. Any other spell the row's mask names (the
 * channel, 5740) is no Aftermath event, and the tick never gives the daze. The row's answer replaces the engine's own
 * cast of 18118, so the daze is cast once.
 */

namespace Warlock
{
    /// What a hit of a spell does for Aftermath.
    enum AftermathKind
    {
        AFTERMATH_NONE,                                     ///< nothing: the spell is no Aftermath event
        AFTERMATH_DAZE,                                     ///< Conflagrate's hit: the roll is for the daze
        AFTERMATH_STUN                                      ///< a tick of Rain of Fire: the roll is for the stun
    };

    /// Registers Aftermath's row on `registry`: the on-proc row of 85113 and 85114; answers 2, the rows registered.
    uint32 RegisterAftermath(SpellHandlerRegistry& registry);

    /// What a hit of the spell `procSpellId` does for Aftermath: AFTERMATH_DAZE for Conflagrate (17962),
    /// AFTERMATH_STUN for Rain of Fire's tick (42223), AFTERMATH_NONE for any other spell.
    AftermathKind AftermathEvent(uint32 procSpellId);

    /// The percent the stun is rolled at: the value of the talent's second effect (6 or 12), at most 100 and at least 0.
    int32 AftermathStunChance(int32 effect1Value);

    /// Whether a roll succeeds: `roll`, a draw of 0 to 99, is below `chance` percent; a chance of 100 or more always
    /// does, a chance of 0 or less never.
    bool AftermathRolls(int32 chance, int32 roll);
}

#endif
