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

#ifndef MANGOSSERVER_SPELLS_CLASSES_DRUID_RESTORATION_LIFEBLOOM_H
#define MANGOSSERVER_SPELLS_CLASSES_DRUID_RESTORATION_LIFEBLOOM_H

#include "spells/classes/druid/Druid.h"

/**
 * @file Lifebloom.h
 * @brief Lifebloom: the bloom its dummy effect gives when the heal over time runs out or is dispelled.
 */

namespace Druid
{
    /// The DummyAura rows of Lifebloom (33763, and 94447, the Tree of Life's) and the crit chance row of the bloom
    /// (33778); answers 3.
    uint32 RegisterLifebloom(SpellHandlerRegistry& registry);

    /// What `healingPower` adds to the bloom of one stack at `coefficient`; 0 for a power of 0 or less.
    int32 LifebloomShare(int32 healingPower, float coefficient);

    /// The amount a Lifebloom of `stacks` holds for its bloom, to the nearest whole: `base` and the spell power share
    /// (LifebloomShare) for each stack, with Gift of Nature's `giftOfNature` percent.
    int32 HeldBloom(int32 base, int32 power, float coefficient, uint32 stacks, int32 giftOfNature);

    /// The bloom of `held`, to the nearest whole: `percents` of it more, times `multiplier`.
    int32 BloomHeal(int32 held, float percents, float multiplier);

    /// The percent `druid`'s spell modifiers put on Lifebloom's periodic healing now, summed.
    float LifebloomPeriodicPercent(Unit& druid);
}

#endif
