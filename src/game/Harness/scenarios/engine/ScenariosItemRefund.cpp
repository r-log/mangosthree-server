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
 * @file ScenariosItemRefund.cpp
 * @brief The return of an item bought for an extended cost (3910 to 3918), through the opcode table.
 *
 * One purchase goes through a vendor's own buy; the others put the right on an item as a loaded row does. The
 * character database is not written: every transaction is dropped. A relog is not played.
 */

#include "Harness/Scenario.h"
#include "Harness/Harness.h"
#include "data/dbc/DB2Stores.h"
#include "data/dbc/DBCStores.h"
#include "data/world/ObjectMgr.h"
#include "entities/creature/Creature.h"
#include "entities/item/Item.h"
#include "entities/player/Player.h"
#include "entities/player/inventory/CurrencyMgr.h"
#include "entities/player/inventory/InventoryMgr.h"
#include "persistence/characters/CharacterTransaction.h"
#include "session/OpcodeTable.h"
#include "session/WorldSession.h"
#include "session/packets/entities/ItemRefundPackets.h"
#include "Opcodes.h"
#include "WorldPacket.h"

#include <algorithm>
#include <cstdio>
#include <string>
#include <vector>

/// Lets a scenario pass played time, which otherwise only the clock does.
struct HarnessPlayedTime
{
    static void Pass(Player& player, uint32 seconds) { player.m_Played_time[PLAYED_TIME_TOTAL] += seconds; }
};

namespace Harness
{
    namespace
    {
        const Pt RP = { -3122.6f, -261.3f, 46.0f };

        uint32 const kHammer = 2361;        // Battleworn Hammer: does not stack
        uint32 const kCrusader = 1900;      // an enchantment
        uint32 const kKeeper = 54443;       // a void storage keeper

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

        /// The first extended cost of the store that `fits`, 0 if none does.
        template <class Fits>
        uint32 FindCost(Fits const& fits)
        {
            for (uint32 id = 1; id < sItemExtendedCostStore.GetNumRows(); ++id)
            {
                ItemExtendedCostEntry const* entry = sItemExtendedCostStore.LookupEntry(id);
                if (entry && fits(ItemRefundRules::CostOf(*entry, 0)))
                {
                    return id;
                }
            }
            return 0;
        }

        /// A cost of one item of one and a currency: what a plain refund gives back.
        uint32 PlainCost()
        {
            return FindCost([](ItemRefundRules::Cost const& cost)
            {
                ItemRefundRules::Part const& part = cost.items[0];
                ItemPrototype const* proto = part.id ? ObjectMgr::GetItemPrototype(part.id) : NULL;
                CurrencyTypesEntry const* currency = cost.currencies[0].id
                                                     ? sCurrencyTypesStore.LookupEntry(cost.currencies[0].id) : NULL;
                return proto && !cost.items[1].id && !proto->MaxCount && !proto->ItemLimitCategory &&
                       part.count <= proto->GetMaxStackSize() &&
                       currency && cost.currencies[0].count;
            });
        }

        class RefundScenario : public Scenario
        {
        public:
            RefundScenario(char const* name, int order) : Scenario(name, order) {}
            bool UsesPlayer() const override { return true; }

            void Prepare() override
            {
                Player* p = SpawnPlayer(RP.x, RP.y, Ground(RP.x, RP.y, RP.z), 0.0f);
                if (!p)
                {
                    Verdict("setup=INVALID(spawn failed)");
                    return;
                }
                CharacterTransaction::Discarding const discard;
                SessionOf(*p)->SetSocketlessSink(&RefundScenario::Heard, this);
                std::string body = Run(p);
                SessionOf(*p)->SetSocketlessSink(NULL, NULL);
                Verdict(body);
            }

        protected:
            virtual std::string Run(Player* p) = 0;

            std::vector<WorldPacket> m_heard;       ///< the refund answers to the last request

            static void Heard(void* context, WorldPacket const& packet)
            {
                if (packet.GetOpcode() == SMSG_SET_ITEM_PURCHASE_DATA || packet.GetOpcode() == SMSG_ITEM_PURCHASE_REFUND_RESULT)
                {
                    // The sink sees a packet before its last bits are written out.
                    WorldPacket heard(packet);
                    heard.FlushBits();
                    static_cast<RefundScenario*>(context)->m_heard.push_back(heard);
                }
            }

            void Send(Player* p, uint16 opcode, uint64 item)
            {
                m_heard.clear();
                WorldPacket packet(opcode, 8);
                packet << uint64(item);
                opcodeTable[opcode].handler(*SessionOf(*p), packet);
            }

            /// Asks for the refund; the result code the client is told, -1 if it is told nothing.
            int Refund(Player* p, uint64 item)
            {
                Send(p, CMSG_ITEM_PURCHASE_REFUND, item);
                for (WorldPacket const& packet : m_heard)
                {
                    if (packet.GetOpcode() == SMSG_ITEM_PURCHASE_REFUND_RESULT && packet.size())
                    {
                        return packet.contents()[packet.size() - 1];
                    }
                }
                return -1;
            }

            bool Told(Player* p, uint64 item)
            {
                Send(p, CMSG_GET_ITEM_PURCHASE_DATA, item);
                return !m_heard.empty();
            }

            static Item* Give(Player* p, uint32 entry = kHammer)
            {
                ItemPosCountVec dest;
                if (p->CanStoreNewItem(NULL_BAG, NULL_SLOT, dest, entry, 1) != EQUIP_ERR_OK)
                {
                    return NULL;
                }
                return p->StoreNewItem(dest, entry, true);
            }

            /// Puts the right on an item, as a loaded row does.
            static void Grant(Player* p, Item* item, uint32 cost, uint64 money, uint32 ago = 0)
            {
                uint32 const bought = p->GetTotalPlayedTime() - ago;
                item->SetUInt32Value(ITEM_FIELD_CREATE_PLAYED_TIME, bought);
                item->LoadRefund({ p->GetGUIDLow(), bought, money, cost });
            }

            static uint64 Raw(Item const* item) { return item->GetObjectGuid().GetRawValue(); }

            static bool Has(Player* p, uint64 guid)
            {
                return p->GetInventoryMgr().GetItemByGuid(ObjectGuid(guid)) != NULL;
            }

            /// Money, the cost's items and its currencies, as one line.
            static std::string Holds(Player* p, ItemRefundRules::Cost const& cost)
            {
                std::string holds = "money " + Num(p->GetMoney());
                for (ItemRefundRules::Part const& part : cost.items)
                {
                    if (part.id)
                    {
                        holds += ", item " + Num(part.id) + " x" + Num(p->GetInventoryMgr().GetItemCount(part.id));
                    }
                }
                for (ItemRefundRules::Part const& part : cost.currencies)
                {
                    if (part.id)
                    {
                        holds += ", currency " + Num(part.id) + " " + Num(p->GetCurrencyMgr().GetCount(part.id));
                    }
                }
                return holds;
            }

            /// Sends a refund that must be refused: the answer is `code`, the item and everything else as before.
            std::string Refused(Player* p, char const* name, uint64 item, ItemRefundRules::Cost const& cost,
                                int code = ItemRefundRules::RESULT_UNABLE)
            {
                bool const had = Has(p, item);
                std::string const before = Holds(p, cost);
                int const result = Refund(p, item);
                std::string const after = Holds(p, cost);
                return Judge(name, result == code && had == Has(p, item) && before == after,
                             "result " + Num(uint32(result)) + (before == after ? "" : ", " + before + " became " + after));
            }
        };

        /// 3910: an item bought from a vendor for currencies is returned for exactly what was paid, once.
        class RefundBought : public RefundScenario
        {
        public:
            RefundBought() : RefundScenario("item-refund-bought", 3910) {}

        protected:
            std::string Run(Player* p) override
            {
                p->SetMoney(100000000);
                uint32 tried = 0;
                for (uint32 entry = 1; entry < 70000 && tried < 40; ++entry)
                {
                    VendorItemData const* list = sObjectMgr.GetNpcVendorItemList(entry);
                    for (uint32 slot = 0; list && slot < list->GetItemCount() && tried < 40; ++slot)
                    {
                        VendorItem const* sold = list->GetItem(slot);
                        ItemPrototype const* proto = sold->ExtendedCost ? ObjectMgr::GetItemPrototype(sold->item) : NULL;
                        ItemExtendedCostEntry const* extended = sold->ExtendedCost
                                                                ? sItemExtendedCostStore.LookupEntry(sold->ExtendedCost) : NULL;
                        if (!proto || !extended || !(proto->Flags & ITEM_FLAG_REFUNDABLE) || proto->GetMaxStackSize() != 1 ||
                            proto->BuyCount != 1 || proto->RequiredReputationFaction || sold->conditionId ||
                            extended->RequiredPersonalArenaRating || extended->ItemID[0])
                        {
                            continue;
                        }
                        ItemRefundRules::Cost cost = ItemRefundRules::CostOf(*extended, 0);
                        if (!cost.currencies[0].id || !sCurrencyTypesStore.LookupEntry(cost.currencies[0].id))
                        {
                            continue;
                        }
                        Creature* vendor = Spawn(entry, RP.x + 2.0f, RP.y, Ground(RP.x + 2.0f, RP.y, RP.z), 3.14159f);
                        ++tried;
                        if (!vendor || !p->GetNPCIfCanInteractWith(vendor->GetObjectGuid(), UNIT_NPC_FLAG_VENDOR))
                        {
                            break;
                        }
                        for (ItemRefundRules::Part const& part : cost.currencies)
                        {
                            if (part.id)
                            {
                                p->ModifyCurrencyCount(part.id, int32(part.count), false, false, true);
                            }
                        }
                        std::string const paid = Holds(p, cost);
                        p->BuyItemFromVendorSlot(vendor->GetObjectGuid(), slot, sold->item, 1, NULL_BAG, NULL_SLOT);
                        Item* item = p->GetInventoryMgr().GetItemByEntry(sold->item);
                        if (!item)
                        {
                            continue;
                        }
                        uint64 const id = Raw(item);
                        std::string const bought = Holds(p, cost);
                        std::string body = Judge("right", item->GetRefund() != NULL, "item " + Num(sold->item));
                        body += " | " + Judge("data", Told(p, id), "purchase data");
                        int const result = Refund(p, id);
                        std::string const back = Holds(p, cost);
                        body += " | " + Judge("returned", result == 0 && !Has(p, id) && back == paid,
                                              "result " + Num(uint32(result)) + ", paid " + paid + ", bought " + bought + ", back " + back);
                        body += " | " + Refused(p, "twice", id, cost);
                        return body;
                    }
                }
                return "bought=INVALID(no vendor item could be bought, tried " + Num(tried) + ")";
            }
        };

        /// 3911: items and currencies come back; another's item, one never bought, one past the limit, enchanted or
        /// socketed, and one in a trade are refused.
        class RefundRefusals : public RefundScenario
        {
        public:
            RefundRefusals() : RefundScenario("item-refund-refusals", 3911) {}

        protected:
            std::string Run(Player* p) override
            {
                uint32 const costId = PlainCost();
                Item* good = Give(p);
                Item* never = Give(p);
                Item* late = Give(p);
                Item* enchanted = Give(p);
                Item* socketed = Give(p);
                Item* traded = Give(p);
                Player* other = SpawnPlayer(RP.x, RP.y + 2.0f, Ground(RP.x, RP.y + 2.0f, RP.z), 0.0f);
                Item* foreign = other ? Give(other) : NULL;
                if (!costId || !good || !never || !late || !enchanted || !socketed || !traded || !foreign)
                {
                    return "refusals=INVALID(no cost, or an item was not made)";
                }
                ItemRefundRules::Cost const cost = ItemRefundRules::CostOf(*sItemExtendedCostStore.LookupEntry(costId), 500);
                // Bought first and then two hours of play: the others are bought after them.
                Grant(p, late, costId, 500);
                HarnessPlayedTime::Pass(*p, ItemRefundRules::REFUND_SECONDS);
                Grant(p, good, costId, 500);
                Grant(p, enchanted, costId, 500);
                Grant(p, socketed, costId, 500);
                Grant(p, traded, costId, 500);
                Grant(other, foreign, costId, 500);

                std::string body = Refused(p, "foreign", Raw(foreign), cost);
                body += " | " + Refused(p, "never-bought", Raw(never), cost);
                body += " | " + Refused(p, "after-limit", Raw(late), cost);
                enchanted->SetEnchantment(PERM_ENCHANTMENT_SLOT, kCrusader, 0, 0);
                body += " | " + Refused(p, "enchanted", Raw(enchanted), cost);
                socketed->SetEnchantment(SOCK_ENCHANTMENT_SLOT, kCrusader, 0, 0);
                body += " | " + Refused(p, "socketed", Raw(socketed), cost);
                traded->SetInTrade(true);
                body += " | " + Refused(p, "in-trade", Raw(traded), cost);
                traded->SetInTrade(false);

                uint64 const id = Raw(good);
                uint64 const money = p->GetMoney();
                uint32 const items = p->GetInventoryMgr().GetItemCount(cost.items[0].id);
                uint32 const currency = p->GetCurrencyMgr().GetCount(cost.currencies[0].id);
                int const result = Refund(p, id);
                body += " | " + Judge("returned", result == 0 && !Has(p, id) && p->GetMoney() == money + 500 &&
                                      p->GetInventoryMgr().GetItemCount(cost.items[0].id) == items + cost.items[0].count &&
                                      p->GetCurrencyMgr().GetCount(cost.currencies[0].id) == currency + cost.currencies[0].count,
                                      "result " + Num(uint32(result)) + ", " + Holds(p, cost));
                body += " | " + Refused(p, "twice", id, cost);
                return body;
            }
        };

        /// 3912: with no room for the returned items (9), or no room under a currency's cap (10), nothing changes; with
        /// full bags an item in them returns, its own slot taking what comes back.
        class RefundNoRoom : public RefundScenario
        {
        public:
            RefundNoRoom() : RefundScenario("item-refund-no-room", 3912) {}

        protected:
            std::string Run(Player* p) override
            {
                uint32 const costId = PlainCost();
                uint32 const cappedId = FindCost([](ItemRefundRules::Cost const& cost)
                {
                    CurrencyTypesEntry const* currency = cost.currencies[0].id
                                                         ? sCurrencyTypesStore.LookupEntry(cost.currencies[0].id) : NULL;
                    return !cost.items[0].id && currency && currency->MaxQty && cost.currencies[0].count;
                });
                // Worn: taking it off the body frees no bag slot for what comes back.
                Item* worn = p->GetInventoryMgr().GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_CHEST);
                Item* held = Give(p);
                if (!costId || !cappedId || !worn || !held)
                {
                    return "no-room=INVALID(no cost, or an item was not made)";
                }
                ItemRefundRules::Cost const cost = ItemRefundRules::CostOf(*sItemExtendedCostStore.LookupEntry(costId), 0);
                ItemRefundRules::Cost const capped = ItemRefundRules::CostOf(*sItemExtendedCostStore.LookupEntry(cappedId), 0);
                Grant(p, worn, costId, 0);
                Grant(p, held, cappedId, 0);
                Item* last = NULL;
                while (Item* more = Give(p))
                {
                    last = more;
                }
                if (!last)
                {
                    return "no-room=INVALID(the bags took nothing)";
                }
                std::string body = Refused(p, "bags-full", Raw(worn), cost, ItemRefundRules::RESULT_BAGS_FULL);
                uint32 const currency = capped.currencies[0].id;
                p->ModifyCurrencyCount(currency, int32(sCurrencyTypesStore.LookupEntry(currency)->MaxQty), false, false, true);
                body += " | " + Refused(p, "currency-cap", Raw(held), capped, ItemRefundRules::RESULT_CURRENCY_CAP);
                Grant(p, last, costId, 0);
                uint64 const id = Raw(last);
                int const result = Refund(p, id);
                body += " | " + Judge("own-slot", result == 0 && !Has(p, id), "result " + Num(uint32(result)) + ", " + Holds(p, cost));
                return body;
            }
        };

        /// 3913: a deposit in the void storage takes the item and with it the right; nothing is paid back.
        class RefundDeposited : public RefundScenario
        {
        public:
            RefundDeposited() : RefundScenario("item-refund-deposited", 3913) {}

        protected:
            std::string Run(Player* p) override
            {
                uint32 const costId = PlainCost();
                Creature* keeper = Spawn(kKeeper, RP.x + 2.0f, RP.y, RP.z, 0.0f);
                Item* item = Give(p);
                if (!costId || !keeper || !item)
                {
                    return "deposited=INVALID(no cost, keeper or item)";
                }
                ItemRefundRules::Cost const cost = ItemRefundRules::CostOf(*sItemExtendedCostStore.LookupEntry(costId), 500);
                Grant(p, item, costId, 500);
                item->SetBinding(true);
                p->SetFlag(PLAYER_FLAGS, PLAYER_FLAGS_VOID_STORAGE_UNLOCKED);
                p->SetMoney(10000000);
                uint64 const id = Raw(item);
                Deposit(p, keeper->GetObjectGuid(), item->GetObjectGuid());
                std::string body = Judge("gone", !Has(p, id), "the item");
                body += " | " + Refused(p, "after-deposit", id, cost);
                return body;
            }

        private:
            /// CMSG_VOID_STORAGE_TRANSFER with one deposit, in the order of the client's writer.
            static void Deposit(Player* p, ObjectGuid npc, ObjectGuid item)
            {
                WorldPacket packet(CMSG_VOID_STORAGE_TRANSFER, 32);
                packet.WriteBit(npc[1]);
                packet.WriteBits(uint32(1), 26);
                packet.WriteGuidMask<4, 6, 7, 0, 1, 5, 3, 2>(item);
                packet.WriteBit(npc[2]);
                packet.WriteBit(npc[0]);
                packet.WriteBit(npc[3]);
                packet.WriteBit(npc[5]);
                packet.WriteBit(npc[6]);
                packet.WriteBit(npc[4]);
                packet.WriteBits(uint32(0), 26);
                packet.WriteBit(npc[7]);
                packet.FlushBits();
                packet.WriteGuidBytes<6, 1, 0, 2, 4, 5, 3, 7>(item);
                packet.WriteByteSeq(npc[5]);
                packet.WriteByteSeq(npc[6]);
                packet.WriteByteSeq(npc[1]);
                packet.WriteByteSeq(npc[4]);
                packet.WriteByteSeq(npc[7]);
                packet.WriteByteSeq(npc[3]);
                packet.WriteByteSeq(npc[2]);
                packet.WriteByteSeq(npc[0]);
                opcodeTable[CMSG_VOID_STORAGE_TRANSFER].handler(*SessionOf(*p), packet);
            }
        };

        /// 3914: transmogrification ends the right of the item that changes look and of the item whose look is taken.
        class RefundTransmogrified : public RefundScenario
        {
        public:
            RefundTransmogrified() : RefundScenario("item-refund-transmogrified", 3914) {}

        protected:
            std::string Run(Player* p) override
            {
                uint32 const costId = PlainCost();
                Creature* npc = NULL;
                for (uint32 entry : { 54442u, 54473u })
                {
                    npc = Spawn(entry, RP.x + 2.0f, RP.y, Ground(RP.x + 2.0f, RP.y, RP.z), 3.14159f);
                    if (npc && p->GetNPCIfCanInteractWith(npc->GetObjectGuid(), UNIT_NPC_FLAG_TRANSMOGRIFIER))
                    {
                        break;
                    }
                    npc = NULL;
                }
                Item* worn = WearChest(p);
                if (!costId || !npc || !worn)
                {
                    return "transmog=INVALID(no cost, transmogrifier or worn item)";
                }
                ItemRefundRules::Cost const cost = ItemRefundRules::CostOf(*sItemExtendedCostStore.LookupEntry(costId), 500);
                p->SetMoney(100000000);
                Grant(p, worn, costId, 500);
                uint32 tried = 0;
                for (uint32 id = 1; id < 100000 && tried < 200; ++id)
                {
                    ItemPrototype const* proto = ObjectMgr::GetItemPrototype(id);
                    if (!proto || !ClothChest(*proto) || proto->DisplayInfoID == worn->GetProto()->DisplayInfoID)
                    {
                        continue;
                    }
                    Item* source = Give(p, id);
                    if (!source)
                    {
                        continue;
                    }
                    ++tried;
                    Grant(p, source, costId, 500);
                    uint64 const sourceId = Raw(source);
                    Look(p, npc->GetObjectGuid(), source);
                    if (worn->GetEnchantmentId(TRANSMOGRIFY_ENCHANTMENT_SLOT) != id)
                    {
                        p->DestroyItem(source->GetBagSlot(), source->GetSlot(), true);
                        continue;
                    }
                    std::string body = Refused(p, "target", Raw(worn), cost);
                    body += " | " + Refused(p, "source", sourceId, cost);
                    return body;
                }
                return "transmog=INVALID(no look could be applied, tried " + Num(tried) + ")";
            }

        private:
            /// A cloth chest whose look can be taken and changed: stats on the template and no flag against it.
            static bool ClothChest(ItemPrototype const& proto)
            {
                return proto.Class == ITEM_CLASS_ARMOR && proto.SubClass == ITEM_SUBCLASS_ARMOR_CLOTH &&
                       proto.InventoryType == INVTYPE_CHEST && proto.Quality >= ITEM_QUALITY_UNCOMMON &&
                       proto.Quality <= ITEM_QUALITY_EPIC && proto.ItemStat[0].ItemStatValue > 0 &&
                       proto.Bonding == BIND_WHEN_EQUIPPED &&
                       !(proto.Flags2 & (ITEM_FLAG2_HORDE_ONLY | ITEM_FLAG2_ALLIANCE_ONLY |
                                         ITEM_FLAG2_CANNOT_BE_TRANSMOGRIFIED | ITEM_FLAG2_CANNOT_TRANSMOGRIFY_OTHERS));
            }

            /// The first such chest he can wear, in the place of the plain one he starts with, which takes no look.
            static Item* WearChest(Player* p)
            {
                p->SetLevel(85);
                if (p->GetInventoryMgr().GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_CHEST))
                {
                    p->DestroyItem(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_CHEST, true);
                }
                for (uint32 id = 1; id < 100000; ++id)
                {
                    ItemPrototype const* proto = ObjectMgr::GetItemPrototype(id);
                    uint16 dest = 0;
                    if (proto && ClothChest(*proto) && p->CanEquipNewItem(NULL_SLOT, dest, id, false) == EQUIP_ERR_OK)
                    {
                        return p->EquipNewItem(dest, id, true);
                    }
                }
                return NULL;
            }

            /// CMSG_TRANSMOGRIFY_ITEMS with one look for the chest.
            static void Look(Player* p, ObjectGuid npc, Item const* source)
            {
                WorldPacket packet(CMSG_TRANSMOGRIFY_ITEMS, 32);
                packet.WriteBits(uint32(1), 22);
                packet.WriteGuidMask<0, 5, 6, 2, 3, 7, 4, 1>(source->GetObjectGuid());
                packet.WriteGuidMask<7, 3, 5, 6, 1, 4, 0, 2>(npc);
                packet.FlushBits();
                packet << uint32(source->GetEntry());
                packet.WriteGuidBytes<1, 5, 0, 4, 6, 7, 3, 2>(source->GetObjectGuid());
                packet << uint32(EQUIPMENT_SLOT_CHEST);
                packet.WriteGuidBytes<7, 2, 5, 4, 3, 1, 6, 0>(npc);
                opcodeTable[CMSG_TRANSMOGRIFY_ITEMS].handler(*SessionOf(*p), packet);
            }
        };
    }

    void RegisterItemRefundScenarios(Runner& r)
    {
        r.Register(new RefundBought());
        r.Register(new RefundRefusals());
        r.Register(new RefundNoRoom());
        r.Register(new RefundDeposited());
        r.Register(new RefundTransmogrified());
    }
}
