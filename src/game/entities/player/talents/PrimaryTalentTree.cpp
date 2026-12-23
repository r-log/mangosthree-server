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

#include "entities/player/talents/PrimaryTalentTree.h"

#include "TalentMgr.h"
#include "data/dbc/DBCStores.h"
#include "entities/player/Player.h"

#include <vector>

void ApplyPrimaryTalentTree(Player& player, uint32 tabId)
{
    TalentMgr& talentMgr = player.GetTalentMgr();
    talentMgr.SetPrimaryTree(talentMgr.ActiveSpec(), tabId);
    if (std::vector<uint32> const* specSpells = GetTalentTreeMasterySpells(tabId))
        for (size_t i = 0; i < specSpells->size(); ++i)
        {
            player.learnSpell(specSpells->at(i), false);
        }

    if (std::vector<uint32> const* specSpells = GetTalentTreePrimarySpells(tabId))
        for (size_t i = 0; i < specSpells->size(); ++i)
        {
            player.learnSpell(specSpells->at(i), false);
        }

    // Update talent tree role-dependent mana regen
    player.UpdateManaRegen();
    player.UpdateArmorSpecializations();
}

bool ChoosePrimaryTalentTree(Player& player, uint32 orderIndex)
{
    if (orderIndex >= MAX_TALENT_TABS)
    {
        return false;
    }

    TalentMgr& talentMgr = player.GetTalentMgr();
    if (talentMgr.PrimaryTree(talentMgr.ActiveSpec()) != 0 || talentMgr.FreePoints() == 0)
    {
        return false;
    }

    uint32 const classId = player.getClass();
    if (classId >= MAX_CLASSES)
    {
        return false;
    }

    uint32 const* tabPages = GetTalentTabPages(classId);
    uint32 const tabId = tabPages ? tabPages[orderIndex] : 0;
    if (tabId == 0)
    {
        return false;
    }

    TalentTabEntry const* tab = sTalentTabStore.LookupEntry(tabId);
    if (!tab || !(tab->ClassMask & player.getClassMask()))
    {
        return false;
    }

    ApplyPrimaryTalentTree(player, tabId);
    return true;
}
