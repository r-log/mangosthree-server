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

#ifndef MANGOSSERVER_SPELLS_CLASSES_SHAMAN_RESTORATION_FOCUSEDINSIGHT_H
#define MANGOSSERVER_SPELLS_CLASSES_SHAMAN_RESTORATION_FOCUSEDINSIGHT_H

#include "spells/classes/shaman/Shaman.h"

class Unit;

/**
 * @file FocusedInsight.h
 * @brief Focused Insight (77794, 77795, 77796): the buff a shock leaves, and the leaves Healing Rain's launch row reads:
 * the leaves of FocusedInsight.cpp.
 *
 * "After casting any Shock spell, your next heal's mana cost is reduced by 25 / 50 / 75 percent of the cost of the Shock
 * spell, and its healing effectiveness is increased by 10 / 20 / 30 percent." The talent's effect 0 holds the cost
 * percent and effect 1 the healing percent (ranks 1 and 2 hold the second on a value-only effect, rank 3 on a dummy
 * aura). An after-cast row on Earth Shock, Flame Shock and Frost Shock casts the buff 77800 on the shaman, hit or miss
 * (the cast finished well either way), with its three effects set from the cast's own cost: a flat cost cut, and the
 * healing percent on the direct heals and on Riptide's heal over time. The buff's one charge falls, by the engine's
 * cast-end rule, at the next cast of a spell its masks name. Healing Rain's launch (HealingRain.cpp) hands the percent on
 * to Healing Rain's heal through 96300.
 */

namespace Shaman
{
    /// Registers Focused Insight's after-cast rows (Earth Shock 8042, Flame Shock 8050, Frost Shock 8056, for a shock he
    /// casts himself: a triggered shock grants nothing) and the check-proc row on the buff 77800 on `registry`; answers 4,
    /// the rows registered.
    uint32 RegisterFocusedInsight(SpellHandlerRegistry& registry);

    /// The cost the buff cuts from his next heal: `rankPercent` of the shock's `cost`, rounded down; 0 for a percent or
    /// a cost of 0 or less.
    int32 FocusedInsightCut(uint32 cost, int32 rankPercent);

    /// Whether a cast of `spellId` is one the buff 77800's masks name (Healing Wave 331, Healing Surge 8004, Chain Heal
    /// 1064, Riptide 61295, Greater Healing Wave 77472, Healing Rain's cast 73920): the only spells its check-proc row
    /// lets reach the engine's cast-end rule, which would otherwise spend the charge at any spell with no class options.
    bool FocusedInsightHeal(uint32 spellId);

    /// The healing percent Healing Rain's heal takes: the amount of the buff 77800's effect 1 on `caster` when he holds
    /// it, else 0.
    int32 FocusedInsightRainPercent(Unit const& caster);
}

#endif
