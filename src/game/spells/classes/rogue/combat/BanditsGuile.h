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

#ifndef MANGOSSERVER_SPELLS_CLASSES_ROGUE_COMBAT_BANDITSGUILE_H
#define MANGOSSERVER_SPELLS_CLASSES_ROGUE_COMBAT_BANDITSGUILE_H

#include "spells/classes/rogue/Rogue.h"

/**
 * @file BanditsGuile.h
 * @brief Bandit's Guile: the insight a rogue gains on one enemy by striking it.
 *
 * Each rank of the talent counts Sinister Strikes and Revealing Strikes that land. Four successes make a level, up to
 * three levels of 10, 20 and 30% more damage to that enemy. The state stands on the rogue, in the script words of the
 * talent's aura, so it outlives a dead enemy; the words are not saved, so a relog starts over. The talent gone, the
 * buff and the enemy's debuff go with it.
 */

namespace Rogue
{
    uint32 const BANDITS_GUILE_RANKS[] = { 84652, 84653, 84654 };
    uint32 const INSIGHTS[] = { 84745, 84746, 84747 };      ///< the rogue's buff of each level
    uint32 const INSIGHT_DEBUFF = 84748;                    ///< what the enemy holds: the damage the rogue does to it
    uint32 const INSIGHT_MS = 15000;                        ///< the client's duration of the four auras

    struct Insight
    {
        uint32 successes = 0;       ///< 0 to 12; the level is successes / 4
        uint32 renewedAt = 0;       ///< server time in ms of the last success that renewed it
        uint32 target = 0;          ///< TargetKey of the enemy it is about
    };

    /// A guid as 32 bits: its low half with its high half folded in.
    uint32 TargetKey(uint64 rawGuid);
    /// The insight after one more success on `target` at `nowMs`: 1 on another target or when its 15 s have passed;
    /// unchanged at 12; else one more, renewed.
    Insight AfterSuccess(Insight const& now, uint32 target, uint32 nowMs);
    /// The milliseconds left at `nowMs`, 0 to INSIGHT_MS.
    uint32 InsightLeft(Insight const& now, uint32 nowMs);
    /// The level at `nowMs`, 0 to 3; 0 once the time is gone.
    uint32 InsightLevel(Insight const& now, uint32 nowMs);

    uint32 RegisterBanditsGuile(SpellHandlerRegistry& registry);
}

#endif
