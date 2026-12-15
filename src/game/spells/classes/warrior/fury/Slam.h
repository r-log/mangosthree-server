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

#ifndef MANGOSSERVER_SPELLS_CLASSES_WARRIOR_SLAM_H
#define MANGOSSERVER_SPELLS_CLASSES_WARRIOR_SLAM_H

#include "spells/classes/warrior/Warrior.h"

/**
 * @file Slam.h
 * @brief What Slam casts when it lands: the leaves of Slam.cpp.
 *
 * Slam (1464) is a dummy effect at its target, with the value its level scaling gives (the client's data: 32 and a
 * coefficient of 0.383, a 1.5 second cast). Slam.cpp registers one row, at the dummy-effect hook of 1464: the caster
 * casts Slam (50782), the hit that holds the damage (145 percent of the weapon with a scaled 250 on top), at the cast's
 * target, triggered, with the dummy's value as its first effect, and the effect ends. The client's log shows only the
 * hits, never the dummy cast.
 *
 * Two talents change the hits. Bloodsurge (46916, "Your next Slam is instant, free, and deals 20% more damage") makes
 * Slam cast 50783, the data's twin of 50782 whose weapon percent is 132 plus 1.168 a level (174 at level 85, 1.2 times
 * 50782's 145), in its place. The cast of Slam spends the buff at its own cast end, before the dummy effect runs
 * (fury/Bloodsurge.cpp), so the dummy reads the cast under way instead: Bloodsurge's -100 percent is the only thing in
 * the client's data that brings Slam's 1.5 second cast time to 0 (Improved Slam's cuts stop at 0.5 seconds, and haste
 * does not touch an ability). Single-Minded Fury (81099, "When you dual-wield one-handed weapons, you deal 20%
 * additional damage and Slam hits with both weapons") adds a second hit with the off-hand weapon, Slam Off-Hand (81101:
 * the data's twin of 50782 for the off hand, which takes the off hand's damage share), and 97992 under Bloodsurge (the
 * same twin as 50783, 174 at level 85). It is cast when both hands hold a weapon that talent's own requirement takes
 * (one-handed axes, maces, swords, fist weapons and daggers): Titan's Grip's two-handers, a shield and an empty hand do
 * not. Each hit is its own cast, and rolls its own miss, dodge and parry.
 */

namespace Warrior
{
    /// Registers Slam's row on `registry`; answers 1, the rows registered.
    uint32 RegisterSlam(SpellHandlerRegistry& registry);

    /// Slam, the dummy cast.
    uint32 const SLAM = 1464;
    /// Slam, the hit the dummy effect casts.
    uint32 const SLAM_HIT = 50782;
    /// Slam under Bloodsurge, the hit the dummy effect casts in place of 50782.
    uint32 const SLAM_HIT_BLOODSURGE = 50783;
    /// Slam Off-Hand, the off-hand hit Single-Minded Fury adds.
    uint32 const SLAM_OFF_HIT = 81101;
    /// Slam Off-Hand under Bloodsurge, the off-hand hit in place of 81101.
    uint32 const SLAM_OFF_HIT_BLOODSURGE = 97992;
    /// Single-Minded Fury: Slam strikes with both weapons; its weapon requirement is the one the two hands must fit.
    uint32 const SINGLE_MINDED_FURY = 81099;

    /// The hit of the main hand: 50783 under Bloodsurge (`bloodsurge`), else 50782.
    uint32 SlamHitFor(bool bloodsurge);

    /// The hit of the off hand: 97992 under Bloodsurge (`bloodsurge`), else 81101.
    uint32 SlamOffHitFor(bool bloodsurge);

    /// Whether Slam strikes with the off hand too: the caster holds Single-Minded Fury (`singleMindedFury`) and the
    /// weapon in each hand fits its requirement (`mainHandFits`, `offHandFits`).
    bool SlamStrikesWithBothHands(bool singleMindedFury, bool mainHandFits, bool offHandFits);

    /// Whether a cast of `castSpellId`, with the cast time `castTimeMs` its start fixed, was a Slam that Bloodsurge
    /// made instant: only the buff's -100 percent takes Slam's 1.5 seconds to 0.
    bool SlamUsedBloodsurge(uint32 castSpellId, int32 castTimeMs);
}

#endif
