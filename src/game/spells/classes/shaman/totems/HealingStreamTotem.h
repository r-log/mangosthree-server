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

#ifndef MANGOSSERVER_SPELLS_CLASSES_SHAMAN_TOTEMS_HEALINGSTREAMTOTEM_H
#define MANGOSSERVER_SPELLS_CLASSES_SHAMAN_TOTEMS_HEALINGSTREAMTOTEM_H

#include "spells/classes/shaman/Shaman.h"

class Unit;

struct SpellEntry;

/**
 * @file HealingStreamTotem.h
 * @brief Healing Stream Totem's tick: its amount, from the totem's own Healing Stream aura (5672), the shaman's healing
 * bonus and Soothing Rains: the leaves of HealingStreamTotem.cpp.
 *
 * HealingStreamTotem.cpp registers a dummy-effect row on 52041, the spell Healing Stream (5672) triggers every two
 * seconds at each party member within 30 yards of the totem. The tick's base is the amount of the totem's own 5672
 * aura (the client text's $5672m1: 28 at level 85), plus 0.0827 of the shaman's healing power (5672 effect 0's
 * coefficient, added to the base: HealingStreamShare), with his healing-done percents on the sum
 * (UnitCombat::SpellHealingBonusDone for 5672); Soothing Rains (16187 and 16205, +25 and +50 percent
 * of the heal, a dummy aura of the shaman) raises the whole of it. The row casts the heal 52042 at the party member
 * with that amount, triggered by the totem, which adds nothing of its own to it.
 */

namespace Shaman
{
    /// Registers Healing Stream Totem's tick row on `registry`; answers 1, the rows registered.
    uint32 RegisterHealingStreamTotem(SpellHandlerRegistry& registry);

    /// The amount of a Healing Stream tick: `withBonus` (the totem's base after the shaman's healing bonus) raised by
    /// `soothingRainsPercent` (the talent's effect 0 amount, 25 or 50; 0 for a shaman without it), rounded down; 0
    /// for an amount below 0.
    int32 HealingStreamAmount(int32 withBonus, int32 soothingRainsPercent);

    /// The spell power share of a Healing Stream tick: `owner`'s healing power for `stream`'s school (5672) times its
    /// effect 0's coefficient (0.0827), scaled by the client's spell scaling for his level as the engine scales a
    /// coefficient (1 at 85), rounded down. UnitCombat::SpellHealingBonusDone does not read it: the effect is a
    /// periodic trigger, not a heal.
    int32 HealingStreamShare(Unit& owner, SpellEntry const& stream);
}

#endif
