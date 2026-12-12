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

#ifndef MANGOSSERVER_COMBAT_RAGE_H
#define MANGOSSERVER_COMBAT_RAGE_H

#include "Platform/Define.h"

struct CalcDamageInfo;

/**
 * @file Rage.h
 * @brief The rage a white swing pays its attacker.
 *
 * A warrior or a bear-form druid gains a fixed amount from each white swing that is not a miss, set by the weapon's base
 * attack time alone: 6.5 rage per second of it (the retail 4.3.4 sniff, build 15595), half for the off hand (patch 4.0.1),
 * more by the percent Anger Management (aura 213) gives. The damage of the swing, its crit, and whether the victim
 * dodged, parried, blocked, absorbed it or was immune to it change nothing. Rage is held in tenths: 10 is one rage.
 */

namespace Combat
{
    /// The rage of one swing, in tenths: floor(65 x T x (100 + pct) / 100000) for a weapon of base attack time T
    /// milliseconds and pct the percent more rage Anger Management gives, halved (whole units) for the off hand, then
    /// times the server's rage income rate.
    uint32 WhiteSwingRage(uint32 baseAttackTimeMs, bool offHand, int32 rageFromDamageDealtPct, float rate);

    /// Whether a swing of this outcome (a MeleeHitOutcome) against this victim state (a VictimState) pays rage: not a
    /// miss, not an evade; an immune swing pays (it leaves the outcome at evade and the state at immune).
    bool SwingPaysRage(uint32 hitOutcome, uint32 victimState);

    /// The rage in tenths a rage user regenerates over `diffMs` milliseconds in combat when his regeneration auras
    /// (aura 85 with misc rage) give `tenthsPerFiveSeconds` in all: that amount times diff over 5000, rounded (Anger
    /// Management's 17 gives 7 a tick of 2000). 0 for an amount that is not above 0.
    uint32 RegenTickRage(int32 tenthsPerFiveSeconds, uint32 diffMs);

    /// The rage the swing pays its attacker, in tenths; 0 unless the attacker is a player whose power type is rage and
    /// the swing pays. It reads the attacker's base attack time of the swing's hand and his aura 213.
    uint32 SwingRage(CalcDamageInfo const& swing);
}

#endif
