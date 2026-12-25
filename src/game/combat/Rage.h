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
#include "data/dbc/SharedDefines.h"

class Unit;
struct CalcDamageInfo;

/**
 * @file Rage.h
 * @brief The rage a white swing pays its attacker, and the rage a hit pays the unit it lands on.
 *
 * A warrior or a bear-form druid gains a fixed amount from each white swing that is not a miss, set by the weapon's base
 * attack time alone: 6.5 rage per second of it (the retail 4.3.4 sniff, build 15595), half for the off hand (patch 4.0.1),
 * more by the percent Anger Management (aura 213) gives. The damage of the swing, its crit, and whether the victim
 * dodged, parried, blocked, absorbed it or was immune to it change nothing. Rage is held in tenths: 10 is one rage.
 *
 * A hit pays the unit it lands on a share of his maximum health, whatever his level: 0.4 rage for each 1% of it the hit
 * takes (the retail 4.3.4 capture of 2012-05-28: 0.38 for five warriors, the range 0.33 to 0.45), at least 1 rage.
 * Berserker Rage (18499) does not scale it: the retail 4.3.4 capture shows no scaling under Berserker Rage.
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

    /// The rage the swing pays its attacker, in tenths; 0 unless the attacker is a player whose power type is rage and
    /// the swing pays. It reads the attacker's base attack time of the swing's hand and his aura 213.
    uint32 SwingRage(CalcDamageInfo const& swing);

    /// The base attack time of `attacker`'s weapon in `hand`, in milliseconds, to the millisecond: the base time field
    /// over the attack speed percent (a float quotient of GetAttackTime can fall one short under haste). The one
    /// reading SwingRage and a script's rage from a swing share.
    uint32 SwingBaseTimeMs(Unit const& attacker, WeaponAttackType hand);

    /// The rage a hit pays the unit it lands on, in tenths: max(10, round(400 x damage / maxHealth)) (0.4 rage for each
    /// 1% of his maximum health the hit takes, at least 1 rage), times `rate` (the server's rage income rate), the
    /// whole tenths. `damage` is what the hit left after armor and block with the part the victim's absorbs took; 0 for
    /// no damage, for no maximum health and for a rate of 0 or less. Berserker Rage does not change it (the retail
    /// 4.3.4 capture shows no scaling under Berserker Rage). The one place the constant lives (the retail 4.3.4
    /// capture of 2012-05-28); the unit that is hit is a warrior or a bear.
    uint32 RageFromDamageTaken(uint32 damage, uint32 maxHealth, float rate);

    /// The rage an ability that missed or was dodged or parried still costs, in tenths: 20% of its cost, the 80% given
    /// back truncated off (the retail 4.3.4 sniff, build 15595: ten clean avoided casts spent 0.163 to 0.193 of the
    /// cost and reported 0.80 to 0.83 of it left; a full immunity gave back 0.01 to 0.08 and is not this).
    uint32 RageSpentOnAvoidedCost(uint32 cost);

    /// The runic power an ability that missed or was dodged or parried still costs, in tenths: a tenth of its cost, the
    /// nine tenths given back truncated off (the retail 4.3.4 sniff, build 15595). Rage keeps its own share.
    uint32 RunicPowerSpentOnAvoidedCost(uint32 cost);

    /// Whether this result of a cast on a unit is an avoidance that spares its cost: a miss, a dodge or a parry. A full
    /// immunity, an evade, a deflect, a reflect, a resist and a block are not.
    bool IsAvoidance(SpellMissInfo miss);

    /// The rage a warrior or a bear loses at each out-of-combat regeneration tick of 2 s, in tenths: 2.5, that is 1.25
    /// a second (the retail 4.3.4 sniff: 243 out-of-combat steps, mean -18.27 with Anger Management running).
    uint32 RageDecayPerRegenTick();

    /// The tenths Anger Management (aura 85, misc 1) pays at its tick number `tick` (1 for the first): the aura gives
    /// `tenthsPerFiveSeconds` each 5 s, paid at ticks of `periodMs`, as whole tenths: floor(r x p x tick / 5000) -
    /// floor(r x p x (tick - 1) / 5000); 17 at 2000 ms gives 6, 7, 7, 7, 7 (6.8 a tick). 0 for tick 0.
    uint32 AngerManagementTick(int32 tenthsPerFiveSeconds, uint32 periodMs, uint32 tick);
}

#endif
