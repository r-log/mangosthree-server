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

#ifndef MANGOSSERVER_SPELLS_CLASSES_WARLOCK_MANAFEED_H
#define MANGOSSERVER_SPELLS_CLASSES_WARLOCK_MANAFEED_H

#include "spells/classes/warlock/Warlock.h"

/**
 * @file ManaFeed.h
 * @brief Mana Feed's mana for the warlock when his demon's Basic Attack crits (91702 and 91706): the leaves of
 * ManaFeed.cpp.
 *
 * The 4.3.4 client data's text of Mana Feed (30326, 85175) reads "When your summoned demon critically hits with its Basic
 * Attack, you instantly gain $s3% total mana": the third effect, a dummy, holds the 2 or 4. Every demon carries the
 * passive 91702, a proc trigger of the mana gift 91706 (an energize of a percent of its master's maximum mana, 1 by the
 * data) whose own chance is 0 and whose class mask is the one Mana Feed's second effect raises by 100: the warlock who
 * holds the talent gives the passive a certain proc, the others none. The world's proc row (the world update 22.16.027)
 * limits the proc to the critical hit of the five Basic Attacks (Firebolt, Lash of Pain, Shadow Bite, Torment, Legion
 * Strike). ManaFeed.cpp registers one row, the on-proc row of 91702, which casts the gift itself at the warlock, as the
 * demon, with the talent's percent (its third effect) for its points in place of the data's 1, and so stops the engine's
 * generic proc from casting the gift with the 1.
 *
 * The patch notes of 4.1.0 read "Mana Feed now restores more mana (four times as much) when the warlock is using a
 * Felguard or Felhunter"; the client's text never changed, so the four-fold is the script's (ManaFeedMultiplier).
 */

namespace Warlock
{
    /// Registers Mana Feed's row on `registry`: the on-proc row of 91702; answers 1, the rows registered.
    uint32 RegisterManaFeed(SpellHandlerRegistry& registry);

    /// How many times the talent's percent a demon of the entry `demonEntry` gives: 4 for a Felguard (17252) and a
    /// Felhunter (417), the patch notes of 4.1.0; 1 for every other creature.
    int32 ManaFeedMultiplier(uint32 demonEntry);

    /// The percent of his maximum mana the warlock gains: `percent` (the talent's third effect, 2 or 4) times
    /// `multiplier` (ManaFeedMultiplier); 0 when either is 0 or less, at most 100. The base points of the gift.
    int32 ManaFeedPoints(int32 percent, int32 multiplier);

    /// Whether the event reaches the gift: it is the passive's one effect (`effIndex`) and a critical hit (`procEx` holds
    /// PROC_EX_CRITICAL_HIT).
    bool ManaFeedTakes(SpellEffectIndex effIndex, uint32 procEx);
}

#endif
