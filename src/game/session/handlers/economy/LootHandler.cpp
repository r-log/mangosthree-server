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
 * @file LootHandler.cpp
 * @brief Defines one WorldSession member: DoLootRelease, which ends the player's looting of a game object, corpse,
 * item or creature and updates the source's loot state.
 */

#include "entities/player/archaeology/PlayerArchaeology.h"
#include "Platform/Define.h"
#include "entities/corpse/Corpse.h"
#include "entities/creature/Creature.h"
#include "entities/gameobject/GameObject.h"
#include "entities/player/Player.h"
#include "Utilities/ObjectGuid.h"
#include "session/WorldSession.h"
#include "entities/item/Item.h"
#include "economy/LootMgr.h"
#include "entities/object/Object.h"
#include "entities/unit/Unit.h"
#include "maps/Map.h"
#include "maps/GatheringActivity.h"
#include "entities/player/inventory/InventoryMgr.h"
#include "data/world/ObjectMgr.h"
#include "social/mail/Mail.h"

namespace
{
    /// Gives `player` what is left in the loot of a used-up item. What does not fit in the bags comes by mail.
    void TakeWhatIsLeft(Player& player, Loot& loot)
    {
        uint32 const slots = loot.GetMaxSlotInLootFor(&player);
        for (uint32 i = 0; i < slots; ++i)
        {
            LootItem const* left = loot.LootItemInSlot(i, &player);
            if (!left)
            {
                continue;                                           // already taken
            }

            ItemPosCountVec dest;
            if (player.CanStoreNewItem(NULL_BAG, NULL_SLOT, dest, left->itemid, left->count) == EQUIP_ERR_OK)
            {
                Item* stored = player.StoreNewItem(dest, left->itemid, true, left->randomPropertyId);
                player.SendNewItem(stored, left->count, false, false);
                continue;
            }

            Item* mailed = Item::CreateItem(left->itemid, left->count, &player, left->randomPropertyId);
            if (!mailed)
            {
                continue;
            }
            mailed->SaveToDB();                                     // before the send, so a failed one does not lose it
            ItemPrototype const* proto = ObjectMgr::GetItemPrototype(left->itemid);
            MailDraft draft(proto ? proto->Name1 : "", "");
            draft.AddItem(mailed);
            draft.SendMailTo(&player, MailSender(MAIL_NORMAL, player.GetGUIDLow(), MAIL_STATIONERY_GM));
        }
    }
}

/**
 * @brief Finalizes loot state updates when a player releases a loot target.
 *
 * @param lguid The guid of the released loot source.
 */
void WorldSession::DoLootRelease(ObjectGuid lguid)
{
    Player* player = GetPlayer();
    Loot* loot;

    player->SetLootGuid(ObjectGuid());
    player->SendLootRelease(lguid);

    player->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_LOOTING);

    if (!player->IsInWorld())
    {
        return;
    }

    if (lguid.IsGameObject())
    {
        GameObject* go = GetPlayer()->GetMap()->GetGameObject(lguid);

        /* Checking if the player is in range of the object. */
        if (!go || ((go->GetOwnerGuid() != _player->GetObjectGuid() && go->GetGoType() != GAMEOBJECT_TYPE_FISHINGHOLE) &&
            !InReach(*go, *_player, INTERACTION_DISTANCE)))
            return;

        loot = &go->loot;

        if (loot->isLooted())
        {
            PlayerArchaeology::FindTaken(*player, lguid);      // a find with nothing in it
        }

        /* The above code is checking if the gameobject is a door, if it is then it uses the door. If
         * the gameobject is a fishing node, then it checks if it has been looted, if it has then it
         * checks if the max success opens is greater than 0, if it is then it sets the loot state to
         * just deactivated, if not then it sets the loot state to ready. If the gameobject is not a
         * door or a fishing node, then it sets the loot state to activated.
         */
        if (go->GetGoType() == GAMEOBJECT_TYPE_DOOR)
        {
            go->UseDoorOrButton();
        }
        else if (loot->isLooted() || go->GetGoType() == GAMEOBJECT_TYPE_FISHINGNODE)
        {
            if (go->GetGoType() == GAMEOBJECT_TYPE_FISHINGHOLE)
            {
                go->AddUse();
                if (go->GetUseCount() >= go->GetGOInfo()->fishinghole.maxSuccessOpens)
                {
                    // whoever takes the last catch used the pool up: a pick for the gatherers' rule
                    NoteGatheringPick(*go, player->GetObjectGuid());
                    go->SetLootState(GO_JUST_DEACTIVATED);
                }
                else
                {
                    go->SetLootState(GO_READY);
                }
            }
            else
            {
                // still open means this release is the one that used it up: a pick for the gatherers' rule. A vein or
                // herb that is no longer open was used up by another; it waits, or is up again, and stays as it is
                bool const usedUp = go->getLootState() == GO_ACTIVATED;
                if (usedUp)
                {
                    NoteGatheringPick(*go, player->GetObjectGuid());
                }
                if (usedUp || !GatheringSkillOf(*go->GetGOInfo()))
                {
                    go->SetLootState(GO_JUST_DEACTIVATED);
                }
            }

            /* Clearing the loot vector. */
            loot->clear();
        }
        else
        {
            go->SetLootState(GO_ACTIVATED);
        }
    }
    else if (lguid.IsCorpse()) // ONLY remove insignia at BG
    {
        Corpse* corpse = _player->GetMap()->GetCorpse(lguid);
        if (!corpse || !InReach(*corpse, *_player, INTERACTION_DISTANCE))
        {
            return;
        }

        loot = &corpse->loot;

        /* Checking if the corpse is looted, if it is, it clears the loot and removes the lootable flag. */
        if (loot->isLooted())
        {
            /* Removing the lootable flag from the corpse. */
            loot->clear();
            corpse->RemoveFlag(CORPSE_FIELD_DYNAMIC_FLAGS, CORPSE_DYNFLAG_LOOTABLE);
        }
    }
    else if (lguid.IsItem())
    {
        Item* pItem = player->GetInventoryMgr().GetItemByGuid(lguid);
        if (!pItem)
        {
            return;
        }

        // Closing the window of a disenchant, a prospect or a milling uses the item up: what was not
        // taken goes to the bags, or the mail when they are full. A container keeps what is left in it and goes once it is empty.
        LootType const type = pItem->loot.loot_type;
        bool const usedUp = type == LOOT_DISENCHANTING || type == LOOT_PROSPECTING || type == LOOT_MILLING;
        if (usedUp)
        {
            TakeWhatIsLeft(*player, pItem->loot);
        }
        else if (!pItem->loot.isLooted())
        {
            return;
        }

        pItem->loot.clear();
        pItem->SetLootState(ITEM_LOOT_REMOVED);
        if (type == LOOT_PROSPECTING || type == LOOT_MILLING)
        {
            uint32 count = 5;                                // one prospect or milling takes five of the stack
            player->DestroyItemCount(pItem, count, true);
        }
        else
        {
            player->DestroyItem(pItem->GetBagSlot(), pItem->GetSlot(), true);
        }
        return; // item can be looted only single player
    }
    else
    {
        Creature* creature = GetPlayer()->GetMap()->GetCreature(lguid);

        /* Checking if the creature is alive and if the player is a rogue. */
        bool lootAllowed = creature && creature->IsAlive() == (player->getClass() == CLASS_ROGUE && creature->loot.loot_type == LOOT_PICKPOCKETING);
        if (!lootAllowed || !InReach(*creature, *_player, INTERACTION_DISTANCE))
        {
            return;
        }

        loot = &creature->loot;

        /* Checking if the creature is looted, if it is then it removes the lootable flag and clears the loot. */
        if (loot->isLooted())
        {
            creature->RemoveFlag(UNIT_DYNAMIC_FLAGS, UNIT_DYNFLAG_LOOTABLE);

            if (!creature->IsAlive())
            {
                creature->AllLootRemovedFromCorpse();
            }

            loot->clear();
        }
        else
        {
            /* Forcing the creature to update its dynamic flags. */
            creature->ForceValuesUpdateAtIndex(UNIT_DYNAMIC_FLAGS);
        }
    }

    /* Removing the player from the looter list. */
    loot->RemoveLooter(player->GetObjectGuid());
}
