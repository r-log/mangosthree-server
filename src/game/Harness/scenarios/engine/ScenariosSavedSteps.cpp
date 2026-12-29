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
 * @file ScenariosSavedSteps.cpp
 * @brief Steps that move money and items between characters, each saved as one transaction (3919 to 3923): an
 *        auction's buyout and outbid, a cash-on-delivery mail and the guild bank, through the opcode table.
 *
 * The character database is not written: each request runs inside one transaction that is dropped. A failing
 * database is not played; the unit tests of CharacterTransaction cover what a failure does.
 */

#include "Harness/Scenario.h"
#include "Harness/Harness.h"
#include "data/world/ObjectMgr.h"
#include "economy/AuctionHouseMgr.h"
#include "entities/creature/Creature.h"
#include "entities/gameobject/GameObject.h"
#include "entities/item/Item.h"
#include "entities/player/Player.h"
#include "entities/player/inventory/InventoryMgr.h"
#include "persistence/characters/CharacterTransaction.h"
#include "session/OpcodeTable.h"
#include "session/WorldSession.h"
#include "social/guilds/Guild.h"
#include "social/guilds/GuildMgr.h"
#include "social/mail/Mail.h"
#include "Opcodes.h"
#include "WorldPacket.h"

#include <cstdio>
#include <ctime>
#include <string>

namespace Harness
{
    namespace
    {
        const Pt SP = { -3122.6f, -261.3f, 46.0f };

        uint32 const kHammer = 2361;        // Battleworn Hammer: does not stack

        std::string Num(uint64 v)
        {
            char buf[24];
            snprintf(buf, sizeof(buf), "%llu", static_cast<unsigned long long>(v));
            return buf;
        }

        std::string Judge(std::string const& name, bool ok, std::string const& seen)
        {
            return name + (ok ? "=OK(" : "=BUG(") + seen + ")";
        }

        class SavedScenario : public Scenario
        {
        public:
            SavedScenario(char const* name, int order) : Scenario(name, order) {}
            bool UsesPlayer() const override { return true; }

            void Prepare() override { Verdict(Run()); }

        protected:
            virtual std::string Run() = 0;

            Player* Person(float aside)
            {
                return SpawnPlayer(SP.x, SP.y + aside, Ground(SP.x, SP.y + aside, SP.z), 0.0f);
            }

            /// Runs `step` with every character write it makes, in a transaction or not, dropped.
            template <class Step>
            static void Dropped(Step const& step)
            {
                CharacterTransaction::Discarding const discard;
                CharacterTransaction::Begin();
                step();
                CharacterTransaction::Commit();
            }

            static void Send(Player* p, WorldPacket& packet)
            {
                Dropped([&] { opcodeTable[packet.GetOpcode()].handler(*SessionOf(*p), packet); });
            }

            static Item* Give(Player* p)
            {
                ItemPosCountVec dest;
                if (p->CanStoreNewItem(NULL_BAG, NULL_SLOT, dest, kHammer, 1) != EQUIP_ERR_OK)
                {
                    return NULL;
                }
                return p->StoreNewItem(dest, kHammer, true);
            }

            /// How many of the player's mails carry exactly this money.
            static uint32 MailsOfMoney(Player* p, uint64 money)
            {
                uint32 found = 0;
                for (PlayerMails::iterator it = p->GetMailBegin(); it != p->GetMailEnd(); ++it)
                {
                    found += (*it)->money == money ? 1 : 0;
                }
                return found;
            }

            /// Whether one of the player's mails carries the item.
            static bool Mailed(Player* p, uint32 itemGuid)
            {
                for (PlayerMails::iterator it = p->GetMailBegin(); it != p->GetMailEnd(); ++it)
                {
                    for (MailItemInfo const& item : (*it)->items)
                    {
                        if (item.item_guid == itemGuid)
                        {
                            return true;
                        }
                    }
                }
                return false;
            }
        };

        /// A seller with a hammer in the auction of an auctioneer who serves these players.
        class AuctionScenario : public SavedScenario
        {
        public:
            using SavedScenario::SavedScenario;

        protected:
            static uint64 const kBid = 100;
            static uint64 const kBuyout = 10000;

            Creature* m_auctioneer = NULL;
            AuctionHouseObject* m_house = NULL;

            /// The auction of the seller's hammer, NULL if it could not be listed.
            AuctionEntry* List(Player* seller)
            {
                for (uint32 entry : { 9858u, 8661u, 15675u, 8670u, 8671u, 8720u, 8672u })
                {
                    m_auctioneer = Spawn(entry, SP.x + 2.0f, SP.y, Ground(SP.x + 2.0f, SP.y, SP.z), 3.14159f);
                    if (m_auctioneer && seller->GetNPCIfCanInteractWith(m_auctioneer->GetObjectGuid(), UNIT_NPC_FLAG_AUCTIONEER))
                    {
                        break;
                    }
                    m_auctioneer = NULL;
                }
                Item* item = Give(seller);
                if (!m_auctioneer || !item)
                {
                    return NULL;
                }
                m_house = sAuctionMgr.GetAuctionsMap(AuctionHouseMgr::GetAuctionHouseEntry(m_auctioneer));
                seller->SetMoney(1000000);
                WorldPacket packet(CMSG_AUCTION_SELL_ITEM, 40);
                packet << m_auctioneer->GetObjectGuid();
                packet << uint32(1);
                packet << item->GetObjectGuid();
                packet << uint32(1);
                packet << uint64(kBid) << uint64(kBuyout) << uint32(MIN_AUCTION_TIME / MINUTE);
                Send(seller, packet);
                for (auto const& [id, auction] : m_house->GetAuctions())
                {
                    if (auction->owner == seller->GetGUIDLow())
                    {
                        return auction;
                    }
                }
                return NULL;
            }

            void Bid(Player* p, uint32 auction, uint64 price)
            {
                WorldPacket packet(CMSG_AUCTION_PLACE_BID, 20);
                packet << m_auctioneer->GetObjectGuid();
                packet << uint32(auction) << uint64(price);
                Send(p, packet);
            }

            /// Lets the hour until the seller is paid pass.
            void Deliver(uint32 auction)
            {
                if (AuctionEntry* entry = m_house->GetAuction(auction))
                {
                    entry->moneyDeliveryTime = time(NULL) - 1;
                    Dropped([&] { m_house->Update(); });
                }
            }
        };

        /// 3919: a buyout takes the money, mails the item to the buyer and the price with the deposit, less the cut,
        /// to the seller, and ends the auction.
        class AuctionBought : public AuctionScenario
        {
        public:
            AuctionBought() : AuctionScenario("saved-auction-buyout", 3919) {}

        protected:
            std::string Run() override
            {
                Player* seller = Person(0.0f);
                Player* buyer = Person(1.0f);
                AuctionEntry* auction = seller && buyer ? List(seller) : NULL;
                if (!auction)
                {
                    return "buyout=INVALID(no auction could be listed)";
                }
                uint32 const id = auction->Id;
                uint32 const item = auction->itemGuidLow;
                buyer->SetMoney(50000);
                Bid(buyer, id, kBuyout);
                std::string body = Judge("paid", buyer->GetMoney() == 50000 - kBuyout, "buyer has " + Num(buyer->GetMoney()));
                body += " | " + Judge("item-mail", Mailed(buyer, item), "the item in the buyer's mail");
                // Kept until the seller is paid: the winning bid gives the cut.
                AuctionEntry* won = m_house->GetAuction(id);
                uint64 const profit = won ? won->bid + won->deposit - won->GetAuctionCut() : 0;
                Deliver(id);
                body += " | " + Judge("gold-mail", MailsOfMoney(seller, profit) == 1, "money " + Num(profit) + " in the seller's mail");
                body += " | " + Judge("gone", !m_house->GetAuction(id), "the entry");
                return body;
            }
        };

        /// 3920: a higher bid mails the outbid bidder his money back.
        class AuctionOutbid : public AuctionScenario
        {
        public:
            AuctionOutbid() : AuctionScenario("saved-auction-outbid", 3920) {}

        protected:
            std::string Run() override
            {
                Player* seller = Person(0.0f);
                Player* first = Person(1.0f);
                Player* second = Person(-1.0f);
                AuctionEntry* auction = seller && first && second ? List(seller) : NULL;
                if (!auction)
                {
                    return "outbid=INVALID(no auction could be listed)";
                }
                uint32 const id = auction->Id;
                first->SetMoney(50000);
                second->SetMoney(50000);
                Bid(first, id, 200);
                std::string body = Judge("first", first->GetMoney() == 50000 - 200 && auction->bidder == first->GetGUIDLow(),
                                         "bid " + Num(auction->bid));
                Bid(second, id, 1000);
                body += " | " + Judge("second", second->GetMoney() == 50000 - 1000 && auction->bidder == second->GetGUIDLow(),
                                      "bid " + Num(auction->bid));
                body += " | " + Judge("refund-mail", MailsOfMoney(first, 200) == 1, "200 in the first bidder's mail");
                // Bought out and paid, so that no auction stays behind the scenario.
                Bid(second, id, kBuyout);
                Deliver(id);
                body += " | " + Judge("cleared", !m_house->GetAuction(id), "the entry");
                return body;
            }
        };

        /// A spawned object of a game object type, at the players' place; NULL if no template of it could be made.
        GameObject* Fixture(Player* p, uint32 type)
        {
            for (uint32 entry = 1; entry < 250000; ++entry)
            {
                GameObjectInfo const* info = ObjectMgr::GetGameObjectInfo(entry);
                if (info && info->type == type)
                {
                    GameObject* object = p->SummonGameObject(entry, p->Where().X(), p->Where().Y(), p->Where().Z(), 0.0f, 0);
                    if (object && p->GetGameObjectIfCanInteractWith(object->GetObjectGuid(), type))
                    {
                        return object;
                    }
                    if (object)
                    {
                        object->Delete();
                    }
                }
            }
            return NULL;
        }

        /// 3921: taking a cash-on-delivery item gives it to the taker and mails his payment to the sender.
        class CodTaken : public SavedScenario
        {
        public:
            CodTaken() : SavedScenario("saved-mail-cod", 3921) {}

        protected:
            std::string Run() override
            {
                Player* sender = Person(0.0f);
                Player* taker = Person(1.0f);
                GameObject* mailbox = taker ? Fixture(taker, GAMEOBJECT_TYPE_MAILBOX) : NULL;
                Item* item = sender ? Item::CreateItem(kHammer, 1, sender) : NULL;
                if (!mailbox || !item)
                {
                    return "cod=INVALID(no mailbox or item)";
                }
                uint32 const guid = item->GetGUIDLow();
                Dropped([&]
                {
                    item->SaveToDB();
                    MailDraft("cod", "").AddItem(item).SetCOD(500)
                    .SendMailTo(MailReceiver(taker), MailSender(MAIL_NORMAL, sender->GetGUIDLow()), MAIL_CHECK_MASK_COPIED);
                });
                uint32 mailId = 0;
                for (PlayerMails::iterator it = taker->GetMailBegin(); it != taker->GetMailEnd(); ++it)
                {
                    mailId = (*it)->COD == 500 ? (*it)->messageID : mailId;
                }
                taker->SetMoney(2000);
                WorldPacket packet(CMSG_MAIL_TAKE_ITEM, 16);
                packet << mailbox->GetObjectGuid();
                packet << uint32(mailId) << uint32(guid);
                Send(taker, packet);
                mailbox->Delete();
                std::string body = Judge("item", taker->GetInventoryMgr().GetItemByGuid(ObjectGuid(HIGHGUID_ITEM, guid)) != NULL,
                                         "in the taker's bags");
                body += " | " + Judge("paid", taker->GetMoney() == 1500, "taker has " + Num(taker->GetMoney()));
                body += " | " + Judge("gold-mail", MailsOfMoney(sender, 500) == 1, "500 in the sender's mail");
                return body;
            }
        };

        /// A guild of one, with a bank tab, and a guild bank beside its master. Disbanded when the scenario is done.
        class BankScenario : public SavedScenario
        {
        public:
            using SavedScenario::SavedScenario;

        protected:
            virtual std::string Use(Player* p, Guild& guild, ObjectGuid bank) = 0;

            std::string Run() override
            {
                Player* p = Person(0.0f);
                GameObject* bank = p ? Fixture(p, GAMEOBJECT_TYPE_GUILD_BANK) : NULL;
                if (!bank)
                {
                    return "bank=INVALID(no guild bank object)";
                }
                Guild* guild = new Guild;
                bool made = false;
                Dropped([&]
                {
                    made = guild->Create(p, "Harness Saved Steps");
                    if (made)
                    {
                        sGuildMgr.AddGuild(guild);
                        guild->CreateNewBankTab();
                        guild->SetBankRightsAndSlots(p->GetRank(), 0, GUILD_BANK_RIGHT_FULL, WITHDRAW_SLOT_UNLIMITED, true);
                    }
                });
                std::string const body = made ? Use(p, *guild, bank->GetObjectGuid()) : "bank=INVALID(no guild)";
                if (made)
                {
                    Dropped([&] { guild->Disband(); });
                }
                delete guild;
                bank->Delete();
                return body;
            }
        };

        /// 3922: gold put into the guild bank is taken out again.
        class BankGold : public BankScenario
        {
        public:
            BankGold() : BankScenario("saved-guild-bank-gold", 3922) {}

        protected:
            std::string Use(Player* p, Guild& guild, ObjectGuid bank) override
            {
                p->SetMoney(10000);
                Money(p, CMSG_GUILD_BANK_DEPOSIT_MONEY, bank, 3000);
                std::string body = Judge("deposit", p->GetMoney() == 7000 && guild.GetGuildBankMoney() == 3000,
                                         "player " + Num(p->GetMoney()) + ", bank " + Num(guild.GetGuildBankMoney()));
                Money(p, CMSG_GUILD_BANK_WITHDRAW_MONEY, bank, 1000);
                body += " | " + Judge("withdraw", p->GetMoney() == 8000 && guild.GetGuildBankMoney() == 2000,
                                      "player " + Num(p->GetMoney()) + ", bank " + Num(guild.GetGuildBankMoney()));
                return body;
            }

        private:
            static void Money(Player* p, uint16 opcode, ObjectGuid bank, uint64 amount)
            {
                WorldPacket packet(opcode, 16);
                packet << bank;
                packet << uint64(amount);
                Send(p, packet);
            }
        };

        /// 3923: an item put into the guild bank is taken out again.
        class BankItem : public BankScenario
        {
        public:
            BankItem() : BankScenario("saved-guild-bank-item", 3923) {}

        protected:
            std::string Use(Player* p, Guild& guild, ObjectGuid bank) override
            {
                Item* item = Give(p);
                if (!item)
                {
                    return "item=INVALID(no item)";
                }
                ObjectGuid const guid = item->GetObjectGuid();
                uint8 const slot = item->GetSlot();
                uint8 const bag = item->GetBagSlot();

                Swap(p, bank, bag, slot, false);
                Item const* stored = guild.GetBankTab(0)->Slots[0];
                std::string body = Judge("deposit", stored && stored->GetObjectGuid() == guid &&
                                         !p->GetInventoryMgr().GetItemByGuid(guid), "in the bank's first slot");
                Swap(p, bank, bag, slot, true);
                body += " | " + Judge("withdraw", !guild.GetBankTab(0)->Slots[0] && p->GetInventoryMgr().GetItemByGuid(guid),
                                      "back in the bags");
                return body;
            }

        private:
            /// CMSG_GUILD_BANK_SWAP_ITEMS between the first tab's first slot and a bag slot.
            static void Swap(Player* p, ObjectGuid bank, uint8 bag, uint8 slot, bool toCharacter)
            {
                WorldPacket packet(CMSG_GUILD_BANK_SWAP_ITEMS, 24);
                packet << bank;
                packet << uint8(0);                             // not bank to bank
                packet << uint8(0) << uint8(0) << uint32(kHammer);
                packet << uint8(0);                             // no auto store
                packet << uint8(bag) << uint8(slot) << uint8(toCharacter ? 1 : 0) << uint32(0);
                Send(p, packet);
            }
        };
    }

    void RegisterSavedStepsScenarios(Runner& r)
    {
        r.Register(new AuctionBought());
        r.Register(new AuctionOutbid());
        r.Register(new CodTaken());
        r.Register(new BankGold());
        r.Register(new BankItem());
    }
}
