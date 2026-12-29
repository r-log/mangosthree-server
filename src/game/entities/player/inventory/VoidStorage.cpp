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

/**
 * @file VoidStorage.cpp
 * @brief The 80 slots of a character's void storage.
 */

#include "VoidStorage.h"

#include <optional>
#include <utility>
#include <vector>

bool VoidStorage::Load(uint32 slot, VoidStorageItem const& item)
{
    if (slot >= SLOTS || m_slots[slot] || !item.id || SlotOf(item.id))
    {
        return false;
    }

    m_slots[slot] = item;
    return true;
}

VoidStorageItem const* VoidStorage::At(uint32 slot) const
{
    return slot < SLOTS && m_slots[slot] ? &*m_slots[slot] : NULL;
}

std::optional<uint32> VoidStorage::SlotOf(uint64 id) const
{
    for (uint32 slot = 0; slot < SLOTS; ++slot)
    {
        if (m_slots[slot] && m_slots[slot]->id == id)
        {
            return slot;
        }
    }
    return std::nullopt;
}

uint32 VoidStorage::Count() const
{
    uint32 count = 0;
    for (std::optional<VoidStorageItem> const& held : m_slots)
    {
        count += held ? 1 : 0;
    }
    return count;
}

std::vector<VoidStorageSlot> VoidStorage::Items() const
{
    std::vector<VoidStorageSlot> items;
    for (uint32 slot = 0; slot < SLOTS; ++slot)
    {
        if (m_slots[slot])
        {
            items.push_back({ slot, *m_slots[slot] });
        }
    }
    return items;
}

std::optional<uint32> VoidStorage::Add(VoidStorageItem const& item)
{
    for (uint32 slot = 0; slot < SLOTS; ++slot)
    {
        if (Load(slot, item))
        {
            return slot;
        }
    }
    return std::nullopt;
}

bool VoidStorage::Remove(uint64 id)
{
    std::optional<uint32> slot = SlotOf(id);
    if (!slot)
    {
        return false;
    }

    m_slots[*slot].reset();
    return true;
}

std::optional<uint32> VoidStorage::Move(uint64 id, uint32 slot)
{
    std::optional<uint32> from = SlotOf(id);
    if (!from || slot >= SLOTS)
    {
        return std::nullopt;
    }

    std::swap(m_slots[*from], m_slots[slot]);
    return from;
}
