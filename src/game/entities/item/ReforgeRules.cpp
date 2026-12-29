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

#include "entities/item/ReforgeRules.h"

#include "data/dbc/DBCStructure.h"

#include <algorithm>

namespace ReforgeRules
{
    Amounts Moved(int32 sourceValue, float sourceMultiplier, float targetMultiplier)
    {
        Amounts amounts;
        amounts.removed = int32(static_cast<float>(sourceValue) * sourceMultiplier);
        amounts.added = int32(static_cast<float>(amounts.removed) * targetMultiplier);
        return amounts;
    }

    Refusal Check(uint32 itemLevel, int32 sourceValue, int32 targetValue, ItemReforgeEntry const& reforge)
    {
        if (itemLevel < MIN_ITEM_LEVEL)
        {
            return Refusal::ItemTooLow;
        }
        if (targetValue > 0)
        {
            return Refusal::HasTargetStat;
        }
        if (sourceValue <= 0)
        {
            return Refusal::NoSourceStat;
        }
        if (Moved(sourceValue, reforge.Source_multiplier, reforge.FinalMultiplier).added <= 0)
        {
            return Refusal::NothingMoved;
        }
        return Refusal::None;
    }

    uint32 Cost(uint32 sellPrice)
    {
        return sellPrice ? std::max(sellPrice, MIN_COST) : COST_WITHOUT_SELL_PRICE;
    }
}
