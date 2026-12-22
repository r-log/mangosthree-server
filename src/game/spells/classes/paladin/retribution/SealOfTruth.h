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

#ifndef MANGOSSERVER_SPELLS_CLASSES_PALADIN_RETRIBUTION_SEALOFTRUTH_H
#define MANGOSSERVER_SPELLS_CLASSES_PALADIN_RETRIBUTION_SEALOFTRUTH_H

#include "spells/classes/paladin/Paladin.h"

/**
 * @file SealOfTruth.h
 * @brief Seal of Truth (31801): Censure from every single-target attack and the extra hit that comes with it: the
 * leaves of SealOfTruth.cpp.
 *
 * SealOfTruth.cpp registers an on-proc row on 31801. Its first effect answers an attack the seal strikes with
 * (Paladin::IsSealTriggerAttack: a white swing and the single-target attacks, never an area attack) by casting Censure
 * (31803) at the victim and, when the victim held Censure before the hit, the extra hit (42463) at the part of its
 * weapon damage the stacks before the hit give: "Once stacked 5 times, each attack also deals 15% weapon damage",
 * which the client's data and the retail 4.3.4 sniff (build 15595, 2012-05-28) show growing a fifth with each stack
 * (the stacks before the hit over 5). Its other two effects (the expertise and the judgement's dummy) never proc. With
 * Seals of Command on the paladin each such attack ends with the talent's strike (Paladin::StrikeSealsOfCommand),
 * the judgement's included.
 */

namespace Paladin
{
    /// Registers Seal of Truth's on-proc row on `registry`; answers 1, the rows registered.
    uint32 RegisterSealOfTruth(SpellHandlerRegistry& registry);

    /// The base points of the extra hit (42463's first effect) when Censure held `stacks` before the attack: `full`
    /// (the effect's own base points, the percent of the weapon's damage at the limit) times `stacks` over `limit`
    /// (the stacks Censure holds at most), the whole number below; `stacks` past `limit` count as `limit`, and a
    /// `limit` of 0 gives 0.
    int32 SealOfTruthHitPoints(int32 full, uint32 stacks, uint32 limit);
}

#endif
