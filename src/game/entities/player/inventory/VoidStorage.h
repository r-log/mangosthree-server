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

/// The void storage a character holds: 80 slots, each empty or holding what a deposit kept of an item.
/// It reads and writes no item, money or database; VoidStorageHandlers moves those and keeps this in step.

#ifndef MANGOS_H_VOIDSTORAGE
#define MANGOS_H_VOIDSTORAGE

#include "Platform/Define.h"

#include <array>
#include <optional>
#include <vector>

/// What a deposit keeps of an item, under an id of its own. Enchantments, gems, a reforge and a
/// transmogrification are not kept.
struct VoidStorageItem
{
    uint64 id = 0;              ///< the storage's own id, never 0 for a held item
    uint32 entry = 0;
    uint64 creator = 0;         ///< the raw guid of the item's creator, 0 when it has none
    int32 randomProperty = 0;   ///< a random property id, a suffix's negated
    uint32 suffixFactor = 0;
};

/// A held item and the slot it is in.
struct VoidStorageSlot
{
    uint32 slot = 0;
    VoidStorageItem item;
};

class VoidStorage
{
    public:
        static constexpr uint32 SLOTS = 80;

        /// Puts a saved row in its slot. False, nothing changed, for a slot past the last, a taken one,
        /// an id of 0 or an id held already.
        bool Load(uint32 slot, VoidStorageItem const& item);

        /// The item in a slot, NULL for an empty one and for a slot past the last.
        VoidStorageItem const* At(uint32 slot) const;

        /// The slot that holds the id.
        std::optional<uint32> SlotOf(uint64 id) const;

        uint32 Count() const;

        /// Every held item with its slot, in slot order.
        std::vector<VoidStorageSlot> Items() const;

        /// Puts the item in the lowest empty slot and answers that slot; nothing when all are taken.
        std::optional<uint32> Add(VoidStorageItem const& item);

        /// Empties the slot holding the id. False when no slot does.
        bool Remove(uint64 id);

        /// Moves the item to the slot, the item there taking its old slot, and answers the old slot.
        /// Nothing, and nothing changed, for an id not held or a slot past the last.
        std::optional<uint32> Move(uint64 id, uint32 slot);

    private:
        std::array<std::optional<VoidStorageItem>, SLOTS> m_slots;
};

#endif
