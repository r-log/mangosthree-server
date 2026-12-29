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
#include <bitset>
#include <functional>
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

/// What loading a character's rows did besides putting each in its own slot.
struct VoidStorageLoad
{
    std::vector<VoidStorageSlot> moved;     ///< held items whose saved slot was not free, with their new one
    std::vector<uint64> unknown;            ///< ids of rows of an unknown item: not held, a slot reserved
    std::vector<uint64> leftOut;            ///< ids of rows no slot could take, or no row may have
};

class VoidStorage
{
    public:
        static constexpr uint32 SLOTS = 80;

        /// Puts an item in a slot. False, nothing changed, for a slot past the last, a taken or
        /// reserved one, an id of 0 or an id held already.
        bool Load(uint32 slot, VoidStorageItem const& item);

        /// Takes a character's saved rows. A row of an item `isKnown` refuses is not held, but
        /// reserves its slot (another one, if that is not free): the row stays saved, and nothing
        /// may use the slot. A known row whose slot is not free takes the first free one.
        VoidStorageLoad Load(std::vector<VoidStorageSlot> const& saved, std::function<bool(uint32 entry)> const& isKnown);

        /// The item in a slot, NULL for an empty one and for a slot past the last.
        VoidStorageItem const* At(uint32 slot) const;

        /// The slot that holds the id.
        std::optional<uint32> SlotOf(uint64 id) const;

        /// How many items are held.
        uint32 Count() const;

        /// How many slots are not free: the held items and the reserved slots.
        uint32 Used() const;

        /// Every held item with its slot, in slot order.
        std::vector<VoidStorageSlot> Items() const;

        /// Puts the item in the lowest free slot and answers that slot; nothing when none is free.
        std::optional<uint32> Add(VoidStorageItem const& item);

        /// Empties the slot holding the id. False when no slot does.
        bool Remove(uint64 id);

        /// Moves the item to the slot, the item there taking its old slot, and answers the old slot.
        /// Nothing, and nothing changed, for an id not held, a slot past the last or a reserved one.
        std::optional<uint32> Move(uint64 id, uint32 slot);

    private:
        /// Reserves the slot, if it is free.
        bool Reserve(uint32 slot);

        std::array<std::optional<VoidStorageItem>, SLOTS> m_slots;
        std::bitset<SLOTS> m_reserved;      ///< slots of saved rows of unknown items
};

#endif
