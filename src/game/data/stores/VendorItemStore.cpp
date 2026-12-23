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

#include "data/stores/VendorItemStore.h"

VendorItemStore::~VendorItemStore()
{
    Clear(true);
    Clear(false);
}

void VendorItemStore::Clear(bool templates)
{
    CacheVendorItemMap& list = List(templates);
    for (CacheVendorItemMap::iterator itr = list.begin(); itr != list.end(); ++itr)
    {
        itr->second.Clear();
    }
    list.clear();
}

VendorItemData const* VendorItemStore::Find(bool templates, uint32 entry) const
{
    CacheVendorItemMap const& list = List(templates);
    CacheVendorItemMap::const_iterator itr = list.find(entry);
    return itr != list.end() ? &itr->second : NULL;
}

VendorItemData* VendorItemStore::FindForEdit(bool templates, uint32 entry)
{
    CacheVendorItemMap& list = List(templates);
    CacheVendorItemMap::iterator itr = list.find(entry);
    return itr != list.end() ? &itr->second : NULL;
}

VendorItemData const* VendorItemStore::FindTemplateOf(CreatureInfo const& creature) const
{
    return creature.VendorTemplateId ? Find(true, creature.VendorTemplateId) : NULL;
}
