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

#ifndef MANGOSSERVER_SPELLS_CLASSES_PALADIN_RETRIBUTION_LONGARMOFTHELAW_H
#define MANGOSSERVER_SPELLS_CLASSES_PALADIN_RETRIBUTION_LONGARMOFTHELAW_H

#include "spells/classes/paladin/Paladin.h"

/**
 * @file LongArmOfTheLaw.h
 * @brief Long Arm of the Law (87168, 87172, Retribution): the leaves of LongArmOfTheLaw.cpp.
 *
 * The talent's text reads "Your Judgement has a 50% (rank 1) or 100% (rank 2) chance to increase your movement speed by
 * 45% for 4 sec when used on targets at or further than 15 yards from you". The talent's auras carry no proc data, so
 * Judgement's cast-end row calls Paladin::LongArmOfTheLawAfter: when the paladin holds a rank, the Judgement's target
 * stands 15 yards or more from him (the distance between their centres, the talent's own text) and the rank's chance
 * lands, he casts 87173 at himself, the 45 percent speed for 4 s. The chance is the rank's first effect (50, 100).
 * The rank holder's own roll is the one a forced roll can answer (Combat::ProcChanceLands).
 */

namespace Paladin
{
    /// Long Arm of the Law has no row of its own: Judgement's cast-end row calls Paladin::LongArmOfTheLawAfter.
    /// Answers 0, the rows registered.
    uint32 RegisterLongArmOfTheLaw(SpellHandlerRegistry& registry);

    /// The distance in yards between the centres of two units (their positions, and no part of their combat reach),
    /// 3 dimensions. Infinite for units in different frames.
    float CentreDistance(Unit const& from, Unit const& to);

    /// Whether a Judgement at a target `centreYards` away is a long arm's: 15 yards or more. A distance that is not
    /// finite (units of different frames) is none.
    bool LongArmReaches(float centreYards);
}

#endif
