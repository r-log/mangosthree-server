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

#ifndef MANGOSSERVER_SPELLS_CLASSES_PALADIN_HOLY_SEALOFINSIGHT_H
#define MANGOSSERVER_SPELLS_CLASSES_PALADIN_HOLY_SEALOFINSIGHT_H

#include "spells/classes/paladin/Paladin.h"

/**
 * @file SealOfInsight.h
 * @brief Seal of Insight's proc (20167): the mana it restores: the leaves of SealOfInsight.cpp.
 *
 * SealOfInsight.cpp registers an effect-value row on 20167's second effect. The seal's aura (20165) casts the proc, and
 * the client's text of the seal reads "restore $20167s1% of the Paladin's base mana": the effect holds that percent (4)
 * and an energize would give that many points, so the row turns it into the part of his base mana. The proc's heal
 * (its first effect) is the engine's own.
 */

namespace Paladin
{
    /// Registers Seal of Insight's effect-value row on `registry`; answers 1, the rows registered.
    uint32 RegisterSealOfInsight(SpellHandlerRegistry& registry);

    /// The mana the proc restores: `percent` of `baseMana`, to the nearest whole point (4 percent of 23422 is 937).
    int32 SealOfInsightMana(uint32 baseMana, int32 percent);
}

#endif
