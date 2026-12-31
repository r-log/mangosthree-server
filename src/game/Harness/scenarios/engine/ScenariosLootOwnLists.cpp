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
 * @file ScenariosLootOwnLists.cpp
 * @brief What is each player's own of a loot (4793, 4794): a party-wide, a conditional, a currency and a quest item
 * are taken only by who has them in his list; a saved container and a mail's loot still give all they hold. And whose
 * a kill's loot is (4796): nobody else opens its corpse or takes from it.
 */

#include "Harness/Scenario.h"
#include "Harness/Harness.h"
#include "data/world/ObjectMgr.h"
#include "data/world/QuestDef.h"
#include "economy/LootMgr.h"
#include "entities/creature/Creature.h"
#include "entities/item/Item.h"
#include "entities/player/Player.h"
#include "entities/player/inventory/CurrencyMgr.h"
#include "entities/player/inventory/InventoryMgr.h"
#include "persistence/characters/CharacterRepository.h"
#include "persistence/characters/social/GroupRepository.h"
#include "session/WorldSession.h"
#include "session/handlers/economy/LootHandlers.h"
#include "session/packets/economy/LootPackets.h"
#include "social/groups/Group.h"
#include "social/groups/GroupRegistry.h"
#include "Opcodes.h"
#include "WorldPacket.h"

#include <memory>
#include <string>

namespace Harness
{
    namespace
    {
        const Pt OL = { -3122.6f, -261.3f, 46.0f };

        uint32 const kCorpse = 23992;                       ///< Putrid Wight
        uint32 const kFragments = 385;                      ///< archaeology fragments, only an archaeologist's
        uint16 const kInscribed = 265;                      ///< loot condition: Inscription 1
        uint16 const kMaster = 272;                         ///< loot condition: Inscription 325
        uint32 const kContainer = 10834;
        uint32 const kMail = 84;                            ///< a mail template with one sure item

        std::string Num(uint64 v) { return std::to_string(v); }

        std::string Judge(char const* name, bool ok, std::string const& seen)
        {
            return std::string(name) + (ok ? "=OK(" : "=BUG(") + seen + ")";
        }

        class OwnListScenario : public Scenario
        {
        public:
            OwnListScenario(char const* name, int order) : Scenario(name, order) {}
            bool UsesPlayer() const override { return true; }

        protected:
            Player* Stand(float off, uint16 inscription, bool archaeologist)
            {
                Player* p = SpawnPlayer(OL.x, OL.y + off, Ground(OL.x, OL.y + off, OL.z), 0.0f);
                StagePlan plan;
                plan.level = 85;
                if (!p || !StagePlayer(*p, plan))
                {
                    return NULL;
                }
                p->SetSkill(SKILL_INSCRIPTION, inscription, 525);
                if (archaeologist)
                {
                    p->SetSkill(SKILL_ARCHAEOLOGY, 1, 525);
                }
                return p;
            }

            static uint32 Held(Player& p, uint32 entry) { return p.GetInventoryMgr().GetItemCount(entry); }
            static uint32 Fragments(Player& p) { return p.GetCurrencyMgr().GetCount(kFragments); }

            static void Take(Player& p, uint8 slot)
            {
                WorldPacket data(CMSG_AUTOSTORE_LOOT_ITEM, 1);
                data << uint8(slot);
                LootHandlers::HandleAutostoreLootItem(*SessionOf(p), data);
            }
        };

        /// 4793: in a group, the slot number alone gets a player nothing that is not listed for him, and nothing one
        /// for all that another took.
        class ListedOnly : public OwnListScenario
        {
        public:
            ListedOnly() : OwnListScenario("loot-take-listed-only", 4793) {}

            void Prepare() override
            {
                Player* mine = Stand(0.0f, 525, true);
                Player* other = Stand(1.0f, 1, false);
                Quest const* quest = NULL;
                for (uint32 id = 1; id < 40000 && !quest; ++id)
                {
                    Quest const* info = sObjectMgr.GetQuestTemplate(id);
                    if (info && AsksPlainItem(*info))
                    {
                        quest = info;
                        m_questItem = info->ReqItemId[0];
                    }
                }
                if (!mine || !other || !quest)
                {
                    Verdict("unlisted=INVALID(no players or quest)");
                    return;
                }
                mine->AddQuest(quest, NULL);
                other->AddQuest(quest, NULL);
                if (!mine->HasQuestForItem(m_questItem) || !other->HasQuestForItem(m_questItem))
                {
                    Verdict("unlisted=INVALID(the quest does not ask for its item)");
                    return;
                }

                // a registered party with no rows: the load sets its id and ends at its unknown leader
                std::unique_ptr<Group> group(new Group());
                GroupDataRow row;
                row.groupId = 0x00F00002;
                group->LoadGroupFromDB(row);
                sGroupRegistry.Add(group.get());
                mine->SetGroup(group.get(), 0);
                other->SetGroup(group.get(), 0);

                Verdict(Run(*mine, *other));

                mine->SetGroup(NULL);
                other->SetGroup(NULL);
                sGroupRegistry.Remove(group.get());
            }

        private:
            /// A quest that hands out nothing, has no timer and asks first for a quest item each player takes once.
            static bool AsksPlainItem(Quest const& quest)
            {
                if (quest.GetSrcItemId() || quest.GetSrcSpell() || quest.GetLimitTime() || !quest.ReqItemCount[0])
                {
                    return false;
                }
                ItemPrototype const* proto = ObjectMgr::GetItemPrototype(quest.ReqItemId[0]);
                return proto && proto->Class == ITEM_CLASS_QUEST && !(proto->Flags & ITEM_FLAG_PARTY_LOOT) &&
                       !proto->Flags2 && !proto->StartQuest;
            }

            uint32 m_questItem = 0;

            std::string Run(Player& mine, Player& other)
            {
                Creature* c = Spawn(kCorpse, OL.x + 2.0f, OL.y, Ground(OL.x + 2.0f, OL.y, OL.z), 3.14f);
                if (!c)
                {
                    return "unlisted=INVALID(no corpse)";
                }
                c->SetLootRecipient(&mine);
                c->SetDeathState(JUST_DIED);
                c->lootForBody = true;                      // its loot is put there by hand
                Loot& loot = c->loot;
                loot.clear();
                loot.AddItem(LootStoreItem(2589, LOOT_ITEM_TYPE_ITEM, 100.0f, 0, kMaster, 1, 1));
                loot.items.back().freeforall = true;        // slot 0: party-wide, on a condition
                loot.AddItem(LootStoreItem(2592, LOOT_ITEM_TYPE_ITEM, 100.0f, 0, kMaster, 1, 1));
                loot.AddItem(LootStoreItem(4306, LOOT_ITEM_TYPE_ITEM, 100.0f, 0, kInscribed, 1, 1));
                loot.AddItem(LootStoreItem(kFragments, LOOT_ITEM_TYPE_CURRENCY, 100.0f, 0, 0, 5, 5));
                loot.AddItem(LootStoreItem(m_questItem, LOOT_ITEM_TYPE_ITEM, -100.0f, 0, 0, 1, 1));    // slot 4
                loot.FillNotNormalLootFor(&mine);
                loot.FillNotNormalLootFor(&other);

                other.SendLoot(c->GetObjectGuid(), LOOT_CORPSE);
                Take(other, 0);
                Take(other, 1);
                Take(other, 3);
                uint32 const unlisted = Held(other, 2589) + Held(other, 2592) + Fragments(other);

                mine.SendLoot(c->GetObjectGuid(), LOOT_CORPSE);
                for (uint8 slot = 0; slot < 5; ++slot)
                {
                    Take(mine, slot);
                }
                bool const took = Held(mine, 2589) == 1 && Held(mine, 2592) == 1 && Held(mine, 4306) == 1 &&
                                  Held(mine, m_questItem) == 1 && Fragments(mine) > 0;

                Take(other, 2);
                Take(other, 4);
                uint32 const twice = Held(other, 4306) + Held(other, m_questItem);

                other.GetSession()->DoLootRelease(c->GetObjectGuid());
                mine.GetSession()->DoLootRelease(c->GetObjectGuid());
                return Judge("unlisted", !unlisted, "the other holds " + Num(unlisted)) + " | " +
                       Judge("listed", took, "cloth " + Num(Held(mine, 2589) + Held(mine, 2592) + Held(mine, 4306)) +
                             ", quest item " + Num(Held(mine, m_questItem)) + ", fragments " + Num(Fragments(mine))) + " | " +
                       Judge("once", !twice, "taken a second time " + Num(twice)) + " | " +
                       Judge("empty", loot.items.empty(), "slots left " + Num(loot.items.size()));
            }
        };

        /// 4794: a container as its saved rows bring it back shows and gives its currency and party-wide item too and
        /// goes once empty, a new one does the same, and a mail's loot gives all it rolled.
        class SavedAndMailed : public OwnListScenario
        {
        public:
            SavedAndMailed() : OwnListScenario("loot-container-and-mail", 4794) {}

            void Prepare() override
            {
                Player* p = Stand(0.0f, 1, true);
                uint32 party = 0;
                for (uint32 id = 1; id < 70000 && !party; ++id)
                {
                    ItemPrototype const* proto = ObjectMgr::GetItemPrototype(id);
                    if (proto && (proto->Flags & ITEM_FLAG_PARTY_LOOT) && !proto->StartQuest && !proto->Flags2 &&
                        p && Store(*p, id))
                    {
                        party = id;
                        p->DestroyItemCount(id, 1, true);
                    }
                }
                Item* saved = p ? Store(*p, kContainer) : NULL;
                if (!saved || !party)
                {
                    Verdict("saved=INVALID(no player, container or party-wide item)");
                    return;
                }

                for (int32 entry : { 2589, -int32(kFragments), int32(party) })
                {
                    LoginItemLootRow row;
                    row.itemId = entry;
                    row.amount = 1;
                    saved->LoadLootFromDB(row);
                }
                ObjectGuid guid = saved->GetObjectGuid();
                p->SendLoot(guid, LOOT_CORPSE);
                uint32 const shown = Window(*p, saved->loot);
                for (uint8 slot = 0; slot < 3; ++slot)
                {
                    Take(*p, slot);
                }
                p->GetSession()->DoLootRelease(guid);
                uint32 const got = Held(*p, 2589) + Held(*p, party);
                uint32 const fragments = Fragments(*p);
                std::string body = Judge("saved", shown == 3 && got == 2 && fragments > 0 &&
                                         !p->GetInventoryMgr().GetItemByGuid(guid),
                                         "shown " + Num(shown) + " of 3, items " + Num(got) + ", fragments " + Num(fragments));

                Item* fresh = Store(*p, kContainer);
                if (!fresh)
                {
                    Verdict(body + " | fresh=INVALID(no room)");
                    return;
                }
                guid = fresh->GetObjectGuid();
                p->SendLoot(guid, LOOT_CORPSE);
                Take(*p, 0);
                Take(*p, 1);
                WorldPacket money(CMSG_LOOT_MONEY, 0);
                LootHandlers::HandleLootMoney(*SessionOf(*p), money);
                p->GetSession()->DoLootRelease(guid);
                uint32 const two = Held(*p, 10831) + Held(*p, 10832);
                body += " | " + Judge("fresh", two == 2 && !p->GetInventoryMgr().GetItemByGuid(guid), "items " + Num(two));

                // as a mail reads its template's loot
                Loot mail(NULL);
                mail.FillLoot(kMail, LootTemplates_Mail, p, true, true);
                uint32 given = 0;
                for (uint32 i = 0; i < mail.GetMaxSlotInLootFor(p); ++i)
                {
                    given += mail.LootItemInSlot(i, p) ? 1 : 0;
                }
                body += " | " + Judge("mail", given && given == mail.items.size(), Num(given) + " of " + Num(mail.items.size()));
                Verdict(body);
            }

        private:
            static Item* Store(Player& p, uint32 entry)
            {
                ItemPosCountVec dest;
                if (p.CanStoreNewItem(NULL_BAG, NULL_SLOT, dest, entry, 1) != EQUIP_ERR_OK)
                {
                    return NULL;
                }
                return p.StoreNewItem(dest, entry, true);
            }

            /// How many entries the player's window of this loot holds, currencies with the items.
            static uint32 Window(Player& p, Loot& loot)
            {
                ByteBuffer data;
                data << LootView(loot, &p, OWNER_PERMISSION);
                uint32 gold = 0;
                uint8 items = 0, currencies = 0;
                data >> gold >> items >> currencies;
                return uint32(items) + currencies;
            }
        };
    }

    namespace
    {
        /// 4796: a kill of two under master loot and a kill of one alone. A stranger opens both and sends slot and
        /// money, a member who left the group does so with his window open, a member sends the slot that is the
        /// master's to give: nothing moves and his looting ends. Those whose kills they are still get everything, and
        /// only to them a corpse sparkles, a friend who joins the lone killer afterwards included.
        class OthersKill : public OwnListScenario
        {
        public:
            OthersKill() : OwnListScenario("loot-kill-of-others", 4796) {}

            void Prepare() override
            {
                Player* master = Stand(0.0f, 1, false);
                Player* member = Stand(1.0f, 1, false);
                Player* stranger = Stand(-1.0f, 1, false);
                Player* lone = Stand(2.0f, 1, false);
                if (!master || !member || !stranger || !lone)
                {
                    Verdict("stranger=INVALID(spawn failed)");
                    return;
                }

                // a registered party with no rows: the load sets its id and ends at its unknown leader
                std::unique_ptr<Group> group(new Group());
                GroupDataRow row;
                row.groupId = 0x00F00003;
                group->LoadGroupFromDB(row);
                sGroupRegistry.Add(group.get());
                group->SetLootMethod(MASTER_LOOT);
                group->SetLooterGuid(master->GetObjectGuid());
                master->SetGroup(group.get(), 0);
                member->SetGroup(group.get(), 0);

                Verdict(Run(*group, *master, *member, *stranger, *lone));

                master->SetGroup(NULL);
                member->SetGroup(NULL);
                sGroupRegistry.Remove(group.get());
            }

        private:
            /// A corpse of `killer`'s with its money and, at slot 0, a cloth at the threshold.
            Creature* Kill(Player& killer, float off, uint32 gold)
            {
                Creature* c = Spawn(kCorpse, OL.x + 2.0f, OL.y + off, Ground(OL.x + 2.0f, OL.y + off, OL.z), 3.14f);
                if (c)
                {
                    c->SetLootRecipient(&killer);
                    c->SetDeathState(JUST_DIED);
                    c->lootForBody = true;                  // its loot is put there by hand
                    c->loot.clear();
                    c->loot.AddItem(LootStoreItem(2589, LOOT_ITEM_TYPE_ITEM, 100.0f, 0, 0, 1, 1));
                    c->loot.gold = gold;
                }
                return c;
            }

            static void Money(Player& p)
            {
                WorldPacket data(CMSG_LOOT_MONEY, 0);
                LootHandlers::HandleLootMoney(*SessionOf(p), data);
            }

            static bool Looting(Player& p)
            {
                return p.HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_LOOTING) || p.GetLootGuid();
            }

            static void Reach(Player& p, Creature& c)
            {
                p.SendLoot(c.GetObjectGuid(), LOOT_CORPSE);
                Take(p, 0);
                Take(p, 1);
                Money(p);
            }

            std::string Run(Group& group, Player& master, Player& member, Player& stranger, Player& lone)
            {
                Creature* shared = Kill(master, 0.0f, 1000);
                Creature* own = Kill(lone, 1.5f, 100);
                if (!shared || !own)
                {
                    return "stranger=INVALID(no corpse)";
                }
                shared->loot.AddItem(LootStoreItem(2592, LOOT_ITEM_TYPE_ITEM, 100.0f, 0, 0, 1, 1));
                shared->loot.items.back().is_underthreshold = true;     // slot 1, anybody's of the group
                uint64 const strangerHad = stranger.GetMoney(), masterHad = master.GetMoney();
                uint64 const memberHad = member.GetMoney(), loneHad = lone.GetMoney();

                Reach(stranger, *shared);
                Reach(stranger, *own);
                uint32 const stolen = Held(stranger, 2589) + Held(stranger, 2592);
                uint64 const pocketed = stranger.GetMoney() - strangerHad;

                // his right ends with the window open
                bool ended = true;
                for (bool money : { false, true })
                {
                    member.SendLoot(shared->GetObjectGuid(), LOOT_CORPSE);
                    member.SetGroup(NULL);
                    if (money)
                    {
                        Money(member);
                    }
                    else
                    {
                        Take(member, 1);
                    }
                    ended = ended && !Looting(member);
                    member.SetGroup(&group, 0);
                }
                bool const gone = ended && !Held(member, 2592) && member.GetMoney() == memberHad;

                lone.SetGroup(&group, 0);
                bool const sparkle = master.isAllowedToLoot(shared) && member.isAllowedToLoot(shared) &&
                                     !stranger.isAllowedToLoot(shared) && lone.isAllowedToLoot(own) &&
                                     !member.isAllowedToLoot(own);
                lone.SetGroup(NULL);

                master.SendLoot(shared->GetObjectGuid(), LOOT_CORPSE);
                member.SendLoot(shared->GetObjectGuid(), LOOT_CORPSE);
                Take(member, 0);                                        // the master's to give
                bool const kept = !Held(member, 2589) && !Looting(member);
                member.SendLoot(shared->GetObjectGuid(), LOOT_CORPSE);
                Take(member, 1);
                Money(member);
                WorldPacket give(CMSG_LOOT_MASTER_GIVE, 17);
                give << shared->GetObjectGuid() << uint8(0) << master.GetObjectGuid();
                LootHandlers::HandleLootMasterGive(*SessionOf(master), give);
                uint64 const paid = (master.GetMoney() - masterHad) + (member.GetMoney() - memberHad);
                uint32 const given = Held(master, 2589), taken = Held(member, 2592);
                member.GetSession()->DoLootRelease(shared->GetObjectGuid());
                master.GetSession()->DoLootRelease(shared->GetObjectGuid());

                Reach(lone, *own);
                lone.GetSession()->DoLootRelease(own->GetObjectGuid());
                bool const alone = Held(lone, 2589) == 1 && lone.GetMoney() - loneHad == 100;

                return Judge("stranger", !stolen && !pocketed, "items " + Num(stolen) + ", money " + Num(pocketed)) + " | " +
                       Judge("left", gone, "nothing for him once out " + Num(gone)) + " | " +
                       Judge("sparkle", sparkle, "for the killers alone " + Num(sparkle)) + " | " +
                       Judge("above", kept, "kept for the master " + Num(kept)) + " | " +
                       Judge("group", given == 1 && taken == 1 && paid == 1000,
                             "given " + Num(given) + ", taken " + Num(taken) + ", money " + Num(paid) + " of 1000") + " | " +
                       Judge("lone", alone, "item and money " + Num(alone));
            }
        };
    }

    void RegisterLootOwnListsScenarios(Runner& r)
    {
        r.Register(new ListedOnly());
        r.Register(new SavedAndMailed());
        r.Register(new OthersKill());
    }
}
