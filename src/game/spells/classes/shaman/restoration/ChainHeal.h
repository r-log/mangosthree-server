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

#ifndef MANGOSSERVER_SPELLS_CLASSES_SHAMAN_RESTORATION_CHAINHEAL_H
#define MANGOSSERVER_SPELLS_CLASSES_SHAMAN_RESTORATION_CHAINHEAL_H

#include "spells/classes/shaman/Shaman.h"

/**
 * @file ChainHeal.h
 * @brief Chain Heal (1064): the rows its heals carry: the leaves of ChainHeal.cpp.
 *
 * ChainHeal.cpp registers an effect-value row on 1064, by which the cast rolls its base amount once and every jump takes
 * that roll, and a done-damage row on it: every hit of the chain, the primary's and each jump's, that lands on
 * a unit holding the shaman's Earth Shield takes Nature's Blessing's percent (Shaman::NaturesBlessingMultiplier), the
 * talent's mask naming Chain Heal.
 *
 * The done-damage row carries Riptide's bonus too. The cast's first hit is its primary target's: it finds whether the target
 * holds the shaman's Riptide (61295), keeps the answer in the cast's word (DamageDoneContext::CastWord) and, when it did,
 * consumes the Riptide of that shaman. Every hit of the cast, the jumps too, then heals Riptide's effect 2 percent more
 * (25) on the whole done amount (Shaman::RiptideChainHealMultiplier).
 */

namespace Shaman
{
    /// Registers Chain Heal's effect-value and done-damage rows on `registry`; answers 2, the rows registered.
    uint32 RegisterChainHeal(SpellHandlerRegistry& registry);

    /// The multiplier a Chain Heal takes on every hit: 1 plus `percent` hundredths when its primary target held the
    /// shaman's Riptide (`consumed`) and `percent` is above 0, else 1.
    float RiptideChainHealMultiplier(bool consumed, int32 percent);
}

#endif
