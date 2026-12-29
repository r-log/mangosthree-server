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

#ifndef MANGOS_H_TRANSMOGRIFICATION
#define MANGOS_H_TRANSMOGRIFICATION

#include "Platform/Define.h"

struct ItemPrototype;

/// The rules of transmogrification, as the 4.3.4 client applies them before it sends a request.
namespace Transmogrification
{
    /// The entries one request can hold: one for each equipment slot that takes an appearance.
    uint32 const MAX_ENTRIES = 12;

    /// Why an appearance cannot go on an item, with the client's codes.
    enum class Refusal : uint8
    {
        None          = 0,
        NoItem        = 1,
        NotSoulbound  = 2,
        Legendary     = 3,
        InvalidType   = 4,
        InvalidTarget = 5,
        Mismatch      = 6,
        SameItem      = 7,
        InvalidSource = 8,
        NoStats       = 9
    };

    /// What the rules read of one item.
    struct Look
    {
        ItemPrototype const* proto = nullptr;
        bool hasStats = false;
        bool soulbound = false;
    };

    /// Whether the equipment slot takes an appearance: head, shoulders, back, chest, wrists, hands,
    /// waist, legs, feet, main hand, off hand and ranged.
    bool IsTransmogrifySlot(uint32 slot);

    /// Whether the item carries stats: a stat of its template or of its random property or suffix, a
    /// scaling distribution, a chance on hit spell, or an equipped spell that procs.
    bool ItemHasStats(ItemPrototype const& proto, int32 randomPropertyId);

    /// Whether the item can take another appearance.
    Refusal CanBeTarget(Look const& target);

    /// Whether the item's appearance can be used at all.
    Refusal CanBeSource(Look const& source);

    /// Whether `source`'s appearance can go on `target`.
    Refusal CanTransmogrify(Look const& source, Look const& target);

    /// Whether the source looks like the target's own item or like what the target shows now.
    bool IsSameAppearance(uint32 sourceDisplayId, uint32 ownDisplayId, uint32 shownDisplayId);
}

#endif
