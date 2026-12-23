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

#ifndef MANGOSSERVER_COMBAT_BLOCK_H
#define MANGOSSERVER_COMBAT_BLOCK_H

#include "Platform/Define.h"

class Unit;

/**
 * @file Block.h
 * @brief What a block takes of a hit, and the chance that it is a critical block.
 *
 * A block stops a share of the hit (BASE_BLOCK_DAMAGE_PERCENT, 30, raised by the unit's block value auras), rounded to
 * the nearest point (retail 4.3.4 capture of 2012-05-28: ten blocks, 124.5 of 415 read 125, 656 of 2186). A critical
 * block stops twice that, at most the hit. Both the white swing and the special attack or spell-class hit ask the same
 * two functions. The chance of a critical block is the unit's critical block auras (aura 253: the Protection mastery,
 * Hold the Line, Shield Block's own effect) and, while Shield Block is up, the part of its miss, dodge, parry and block
 * chances against the attacker that is above 100% (patch 4.0.3a: "if your total chance to block or avoid an attack
 * exceeds 100%, your chance to critically block is increased by the excess").
 */

namespace Combat
{
    /// What a block of the hit `damage` stops, in whole points: `pct` percent of it, half up. 0 for no damage and for a
    /// percent of 0 or less.
    uint32 BlockedAmount(uint32 damage, float pct);

    /// The part of the four chances that is above 100, in percent: the sum of `miss`, `dodge`, `parry` and `block` less
    /// 100, and 0 when the sum is 100 or less. The four are percents of one roll's table.
    float ShieldBlockExcess(float miss, float dodge, float parry, float block);

    /// The chance, in whole percent, that a block of `attacker`'s hit on `victim` is a critical block: the total of the
    /// victim's critical block auras (aura 253) plus, while he holds an aura of a spell Spells::ExcessToCriticalBlock
    /// names, the whole percent of ShieldBlockExcess of the four chances the white roll is given: the attacker's miss
    /// chance against him (UnitCombat::MeleeMissChanceCalc, main hand) and his dodge, parry and block chances.
    int32 CriticalBlockChance(Unit const& victim, Unit const& attacker);
}

#endif
