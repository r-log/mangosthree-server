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
 * @file ScenariosVoidStorage.cpp
 * @brief The void storage (orders 3820-3828).
 *
 * A human warrior beside Vaultkeeper Razhid (54443) sends the client's four void storage packets through the opcode
 * table. The character database is not written: every handler's transaction is dropped. A relog is not played; the
 * harness loads no character.
 */

#include "Harness/Scenario.h"
#include "Harness/Harness.h"
#include "data/dbc/DBCStores.h"
#include "data/world/ObjectMgr.h"
#include "entities/creature/Creature.h"
#include "entities/item/Item.h"
#include "entities/player/Player.h"
#include "entities/player/interaction/TradeData.h"
#include "entities/player/inventory/InventoryMgr.h"
#include "entities/player/inventory/VoidStorage.h"
#include "entities/player/inventory/VoidStorageRules.h"
#include "persistence/characters/CharacterTransaction.h"
#include "session/OpcodeTable.h"
#include "session/WorldSession.h"
#include "session/packets/entities/VoidStoragePackets.h"
#include "Opcodes.h"
#include "WorldPacket.h"

#include <algorithm>
#include <cstdio>
#include <string>
#include <vector>

namespace Harness
{
    namespace
    {
        const Pt VP = { -3122.6f, -261.3f, 46.0f };

        uint32 const kKeeper = 54443;
        uint32 const kWolf = 2958;
        uint32 const kHammer = 2361;        // Battleworn Hammer: does not stack, has durability
        uint32 const kBread = 4540;         // Tough Hunk of Bread: stacks
        uint32 const kPouch = 828;          // a six slot bag
        uint32 const kCrusader = 1900;      // an enchantment
        uint64 const kSeed = uint64(1) << 40;   // seeded storage ids, clear of the ids a deposit takes

        typedef std::vector<uint64> Ids;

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

        bool Same(WorldPacket a, WorldPacket b)
        {
            a.FlushBits();
            b.FlushBits();
            return a.GetOpcode() == b.GetOpcode() && a.size() == b.size() &&
                   std::equal(a.contents(), a.contents() + a.size(), b.contents());
        }

        class VoidScenario : public Scenario
        {
        public:
            VoidScenario(char const* name, int order) : Scenario(name, order) {}
            bool UsesPlayer() const override { return true; }

            void Prepare() override
            {
                Creature* keeper = Spawn(kKeeper, VP.x + 2.0f, VP.y, VP.z, 0.0f);
                Player* p = SpawnPlayer(VP.x, VP.y, Ground(VP.x, VP.y, VP.z), 0.0f);
                if (!keeper || !p)
                {
                    Verdict("setup=INVALID(spawn failed)");
                    return;
                }
                m_keeper = keeper->GetObjectGuid();
                SessionOf(*p)->SetSocketlessSink(&VoidScenario::Heard, this);
                std::string body = Run(p);
                SessionOf(*p)->SetSocketlessSink(NULL, NULL);
                Verdict(body);
            }

        protected:
            virtual std::string Run(Player* p) = 0;

            ObjectGuid m_keeper;
            std::vector<WorldPacket> m_heard;       ///< the void storage answers to the last request
            uint32 m_updatesFirst = 0;              ///< the object updates sent before the first of them

            static void Heard(void* context, WorldPacket const& packet)
            {
                switch (packet.GetOpcode())
                {
                    case SMSG_UPDATE_OBJECT:
                        if (static_cast<VoidScenario*>(context)->m_heard.empty())
                        {
                            ++static_cast<VoidScenario*>(context)->m_updatesFirst;
                        }
                        break;
                    case SMSG_VOID_STORAGE_FAILED:
                    case SMSG_VOID_TRANSFER_RESULT:
                    case SMSG_VOID_STORAGE_CONTENTS:
                    case SMSG_VOID_STORAGE_TRANSFER_CHANGES:
                    case SMSG_VOID_ITEM_SWAP_RESPONSE:
                        {
                        // The sink sees a packet before its last bits are written out.
                        WorldPacket heard(packet);
                        heard.FlushBits();
                        static_cast<VoidScenario*>(context)->m_heard.push_back(heard);
                    }
                        break;
                    default:
                        break;
                }
            }

            /// Hands a request to the opcode table's handler, its database writes dropped.
            void Send(Player* p, WorldPacket& packet)
            {
                m_heard.clear();
                m_updatesFirst = 0;
                CharacterTransaction::Discarding const discard;
                opcodeTable[packet.GetOpcode()].handler(*SessionOf(*p), packet);
            }

            // The four requests, in the order of the client's writers.

            void Unlock(Player* p, ObjectGuid npc)
            {
                WorldPacket packet(CMSG_UNLOCK_VOID_STORAGE, 9);
                packet.WriteGuidMask<4, 5, 3, 0, 2, 1, 7, 6>(npc);
                packet.FlushBits();
                packet.WriteGuidBytes<7, 1, 2, 3, 5, 0, 6, 4>(npc);
                Send(p, packet);
            }

            void Query(Player* p, ObjectGuid npc)
            {
                WorldPacket packet(CMSG_QUERY_VOID_STORAGE, 9);
                packet.WriteGuidMask<4, 0, 5, 7, 6, 3, 1, 2>(npc);
                packet.FlushBits();
                packet.WriteGuidBytes<5, 6, 3, 7, 1, 0, 4, 2>(npc);
                Send(p, packet);
            }

            void Swap(Player* p, uint64 id, uint32 slot)
            {
                ObjectGuid const npc = m_keeper;
                ObjectGuid const item(id);
                WorldPacket packet(CMSG_SWAP_VOID_ITEM, 22);
                packet << uint32(slot);
                packet.WriteBit(npc[2]);
                packet.WriteBit(npc[4]);
                packet.WriteBit(npc[0]);
                packet.WriteBit(item[2]);
                packet.WriteBit(item[6]);
                packet.WriteBit(item[5]);
                packet.WriteBit(npc[1]);
                packet.WriteBit(npc[7]);
                packet.WriteBit(item[3]);
                packet.WriteBit(item[7]);
                packet.WriteBit(item[0]);
                packet.WriteBit(npc[6]);
                packet.WriteBit(npc[5]);
                packet.WriteBit(npc[3]);
                packet.WriteBit(item[1]);
                packet.WriteBit(item[4]);
                packet.FlushBits();
                packet.WriteByteSeq(npc[1]);
                packet.WriteByteSeq(item[3]);
                packet.WriteByteSeq(item[2]);
                packet.WriteByteSeq(item[4]);
                packet.WriteByteSeq(npc[3]);
                packet.WriteByteSeq(npc[0]);
                packet.WriteByteSeq(item[6]);
                packet.WriteByteSeq(item[1]);
                packet.WriteByteSeq(npc[5]);
                packet.WriteByteSeq(item[5]);
                packet.WriteByteSeq(npc[6]);
                packet.WriteByteSeq(item[0]);
                packet.WriteByteSeq(npc[2]);
                packet.WriteByteSeq(npc[7]);
                packet.WriteByteSeq(npc[4]);
                packet.WriteByteSeq(item[7]);
                Send(p, packet);
            }

            void Transfer(Player* p, Ids const& deposits, Ids const& withdrawals, ObjectGuid npc)
            {
                WorldPacket packet(CMSG_VOID_STORAGE_TRANSFER, 64);
                packet.WriteBit(npc[1]);
                packet.WriteBits(uint32(deposits.size()), 26);
                for (uint64 raw : deposits)
                {
                    packet.WriteGuidMask<4, 6, 7, 0, 1, 5, 3, 2>(ObjectGuid(raw));
                }
                packet.WriteBit(npc[2]);
                packet.WriteBit(npc[0]);
                packet.WriteBit(npc[3]);
                packet.WriteBit(npc[5]);
                packet.WriteBit(npc[6]);
                packet.WriteBit(npc[4]);
                packet.WriteBits(uint32(withdrawals.size()), 26);
                for (uint64 raw : withdrawals)
                {
                    packet.WriteGuidMask<4, 7, 1, 0, 2, 3, 5, 6>(ObjectGuid(raw));
                }
                packet.WriteBit(npc[7]);
                packet.FlushBits();
                for (uint64 raw : deposits)
                {
                    packet.WriteGuidBytes<6, 1, 0, 2, 4, 5, 3, 7>(ObjectGuid(raw));
                }
                packet.WriteByteSeq(npc[5]);
                packet.WriteByteSeq(npc[6]);
                for (uint64 raw : withdrawals)
                {
                    packet.WriteGuidBytes<3, 0, 1, 6, 2, 7, 5, 4>(ObjectGuid(raw));
                }
                packet.WriteByteSeq(npc[1]);
                packet.WriteByteSeq(npc[4]);
                packet.WriteByteSeq(npc[7]);
                packet.WriteByteSeq(npc[3]);
                packet.WriteByteSeq(npc[2]);
                packet.WriteByteSeq(npc[0]);
                Send(p, packet);
            }

            void Transfer(Player* p, Ids const& deposits, Ids const& withdrawals)
            {
                Transfer(p, deposits, withdrawals, m_keeper);
            }

            // What came back.

            std::string Answers() const
            {
                std::string seen;
                for (WorldPacket const& packet : m_heard)
                {
                    seen += seen.empty() ? "" : " ";
                    seen += LookupOpcodeName(packet.GetOpcode());
                    if (packet.GetOpcode() == SMSG_VOID_TRANSFER_RESULT || packet.GetOpcode() == SMSG_VOID_STORAGE_FAILED)
                    {
                        seen += ":" + Num(packet.contents()[0]);
                    }
                }
                return seen.empty() ? "no answer" : seen;
            }

            bool Answered(WorldPacket const& expected) const
            {
                return m_heard.size() == 1 && Same(m_heard[0], expected);
            }

            bool Result(uint32 result) const
            {
                WorldPacket expected;
                VoidStoragePackets::BuildTransferResult(expected, result);
                return Answered(expected);
            }

            bool Failed() const
            {
                WorldPacket expected;
                VoidStoragePackets::BuildFailed(expected, VoidStorageRules::RESULT_INTERNAL_ERROR);
                return Answered(expected);
            }

            bool SwapAnswered(uint64 first, uint32 firstSlot, uint64 second, uint32 secondSlot) const
            {
                WorldPacket expected;
                VoidStoragePackets::BuildSwapResponse(expected, first, firstSlot, second, secondSlot);
                return Answered(expected);
            }

            /// The changes packet of these additions and removals, then a result of 0.
            bool Changed(std::vector<VoidStorageSlot> const& added, Ids const& removed) const
            {
                WorldPacket changes, result;
                VoidStoragePackets::BuildTransferChanges(changes, added, removed);
                VoidStoragePackets::BuildTransferResult(result, VoidStorageRules::RESULT_OK);
                return m_heard.size() == 2 && Same(m_heard[0], changes) && Same(m_heard[1], result);
            }

            // The character.

            static void UnlockedFor(Player* p, uint64 money)
            {
                p->SetFlag(PLAYER_FLAGS, PLAYER_FLAGS_VOID_STORAGE_UNLOCKED);
                p->SetMoney(money);
            }

            static Item* Give(Player* p, uint32 entry, uint32 count = 1)
            {
                ItemPosCountVec dest;
                if (p->CanStoreNewItem(NULL_BAG, NULL_SLOT, dest, entry, count) != EQUIP_ERR_OK)
                {
                    return NULL;
                }
                return p->StoreNewItem(dest, entry, true);
            }

            /// A soulbound item that may be deposited.
            static Item* Bound(Player* p, uint32 entry = kHammer)
            {
                Item* item = Give(p, entry);
                if (item)
                {
                    item->SetBinding(true);
                }
                return item;
            }

            static uint64 Raw(Item const* item)
            {
                return item->GetObjectGuid().GetRawValue();
            }

            static bool Has(Player* p, uint64 guid)
            {
                return p->GetInventoryMgr().GetItemByGuid(ObjectGuid(guid)) != NULL;
            }

            /// Puts an item straight into the storage, as a loaded row does.
            static uint64 Seed(Player* p, uint32 slot, uint64 id)
            {
                VoidStorageItem item;
                item.id = id;
                item.entry = kHammer;
                p->GetInventoryMgr().GetVoidStorage().Load(slot, item);
                return id;
            }

            static Ids Stored(Player* p)
            {
                Ids ids;
                for (VoidStorageSlot const& held : p->GetInventoryMgr().GetVoidStorage().Items())
                {
                    ids.push_back(held.item.id * 100 + held.slot);
                }
                return ids;
            }

            /// Sends a transfer that must be refused with `result`: the money, the storage and the named items as
            /// before.
            std::string Refused(Player* p, char const* name, Ids const& deposits, Ids const& withdrawals, uint32 result)
            {
                uint64 const money = p->GetMoney();
                Ids const stored = Stored(p);
                std::vector<bool> had;
                for (uint64 guid : deposits)
                {
                    had.push_back(Has(p, guid));
                }
                Transfer(p, deposits, withdrawals);
                bool same = money == p->GetMoney() && stored == Stored(p);
                for (size_t i = 0; i < deposits.size(); ++i)
                {
                    same = same && had[i] == Has(p, deposits[i]);
                }
                return Judge(name, same && Result(result), Answers() + (same ? "" : ", something changed"));
            }
        };

        /// 3820: the unlock costs 100 gold once; too little money and a creature that is no keeper change nothing. The
        /// open window follows the contents alone: they come unasked, after the player flag.
        class VoidUnlock : public VoidScenario
        {
        public:
            VoidUnlock() : VoidScenario("void-storage-unlock", 3820) {}

        protected:
            std::string Run(Player* p) override
            {
                auto unlocked = [p]() { return p->HasFlag(PLAYER_FLAGS, PLAYER_FLAGS_VOID_STORAGE_UNLOCKED); };
                auto seen = [p, &unlocked]() { return "money " + Num(p->GetMoney()) + ", unlocked " + Num(unlocked()); };

                p->SetMoney(500000);
                Unlock(p, m_keeper);
                std::string body = Judge("poor", !unlocked() && p->GetMoney() == 500000, seen());

                p->SetMoney(2000000);
                Creature* wolf = Spawn(kWolf, VP.x - 2.0f, VP.y, VP.z, 0.0f);
                Unlock(p, wolf ? wolf->GetObjectGuid() : ObjectGuid());
                body += " | " + Judge("wrong-npc", !unlocked() && p->GetMoney() == 2000000, seen());

                Unlock(p, m_keeper);
                body += " | " + Judge("unlock", unlocked() && p->GetMoney() == 1000000, seen());
                WorldPacket contents;
                VoidStoragePackets::BuildContents(contents, {});
                body += " | " + Judge("window", Answered(contents) && m_updatesFirst > 0,
                                      Answers() + ", updates first " + Num(m_updatesFirst));

                Unlock(p, m_keeper);
                body += " | " + Judge("again", unlocked() && p->GetMoney() == 1000000, seen());
                return body;
            }
        };

        /// 3821: before the unlock every request is refused and answered.
        class VoidLocked : public VoidScenario
        {
        public:
            VoidLocked() : VoidScenario("void-storage-locked", 3821) {}

        protected:
            std::string Run(Player* p) override
            {
                p->SetMoney(1000000);
                Item* item = Bound(p);
                if (!item)
                {
                    return "locked=INVALID(no room)";
                }
                uint64 const guid = Raw(item);
                uint64 const id = Seed(p, 0, kSeed + 7);

                Query(p, m_keeper);
                std::string body = Judge("query", Failed(), Answers());
                body += " | " + Refused(p, "deposit", { guid }, {}, VoidStorageRules::RESULT_INTERNAL_ERROR);
                body += " | " + Refused(p, "withdraw", {}, { id }, VoidStorageRules::RESULT_INTERNAL_ERROR);
                Swap(p, id, 3);
                body += " | " + Judge("swap", SwapAnswered(0, 0, 0, 0) && p->GetInventoryMgr().GetVoidStorage().SlotOf(id).value_or(99) == 0, Answers());
                return body;
            }
        };

        /// 3822: a deposit costs 25 gold an item and the items are gone; the contents name what is kept.
        class VoidDeposit : public VoidScenario
        {
        public:
            VoidDeposit() : VoidScenario("void-storage-deposit", 3822) {}

        protected:
            std::string Run(Player* p) override
            {
                UnlockedFor(p, 1000000);
                Item* first = Bound(p);
                Item* second = Bound(p);
                if (!first || !second)
                {
                    return "deposit=INVALID(no room)";
                }
                uint64 const guids[2] = { Raw(first), Raw(second) };
                first->SetGuidValue(ITEM_FIELD_CREATOR, p->GetObjectGuid());
                uint32 const before = p->GetInventoryMgr().GetItemCount(kHammer);

                Transfer(p, { guids[0], guids[1] }, {});
                std::vector<VoidStorageSlot> const held = p->GetInventoryMgr().GetVoidStorage().Items();
                if (held.size() != 2)
                {
                    return Judge("deposit", false, "stored " + Num(held.size()) + ", " + Answers());
                }
                bool const gone = !Has(p, guids[0]) && !Has(p, guids[1]) && p->GetInventoryMgr().GetItemCount(kHammer) == before - 2;
                std::string body = Judge("deposit", gone && p->GetMoney() == 500000 && Changed(held, {}),
                                         "gone " + Num(gone) + ", money " + Num(p->GetMoney()) + ", " + Answers());

                bool const kept = held[0].slot == 0 && held[1].slot == 1 && held[0].item.entry == kHammer &&
                                  held[0].item.creator == p->GetObjectGuid().GetRawValue() && held[1].item.creator == 0 &&
                                  held[0].item.id != held[1].item.id;
                body += " | " + Judge("kept", kept, "slots " + Num(held[0].slot) + "," + Num(held[1].slot));

                Query(p, m_keeper);
                WorldPacket contents;
                VoidStoragePackets::BuildContents(contents, held);
                body += " | " + Judge("contents", Answered(contents), Answers());
                return body;
            }
        };

        /// 3823: a withdrawal is free and makes a soulbound item with the creator, the random property or suffix and
        /// its factor back, its enchantment gone, at full durability and charges. An item kept without a random
        /// property comes back without one, though its template rolls one.
        class VoidWithdraw : public VoidScenario
        {
        public:
            VoidWithdraw() : VoidScenario("void-storage-withdraw", 3823) {}

        protected:
            std::string Run(Player* p) override
            {
                UnlockedFor(p, 1000000);
                uint32 property = 0;
                for (uint32 id = 1; id < sItemRandomPropertiesStore.GetNumRows() && !property; ++id)
                {
                    property = sItemRandomPropertiesStore.LookupEntry(id) ? id : 0;
                }
                int32 suffix = 0;
                for (uint32 id = 1; id < sItemRandomSuffixStore.GetNumRows() && !suffix; ++id)
                {
                    suffix = sItemRandomSuffixStore.LookupEntry(id) ? -int32(id) : 0;
                }
                uint32 const kFactor = 777;
                Item* rolled = Bound(p);
                Item* suffixed = Bound(p);
                Item* plain = BoundSuch(p, [](ItemPrototype const& proto) { return proto.RandomProperty || proto.RandomSuffix; });
                Item* charged = BoundSuch(p, [](ItemPrototype const& proto) { return proto.Spells[0].SpellCharges != 0; });
                if (!rolled || !suffixed || !plain || !charged || !property || !suffix)
                {
                    return "withdraw=INVALID(an item, a random property or a suffix is missing)";
                }
                rolled->SetItemRandomProperties(int32(property));
                rolled->SetGuidValue(ITEM_FIELD_CREATOR, p->GetObjectGuid());
                rolled->SetEnchantment(PERM_ENCHANTMENT_SLOT, kCrusader, 0, 0);
                suffixed->SetItemRandomProperties(suffix);
                suffixed->SetUInt32Value(ITEM_FIELD_PROPERTY_SEED, kFactor);
                // Kept without the property it was made with.
                plain->SetInt32Value(ITEM_FIELD_RANDOM_PROPERTIES_ID, 0);
                for (uint32 slot = PROP_ENCHANTMENT_SLOT_0; slot <= PROP_ENCHANTMENT_SLOT_4; ++slot)
                {
                    plain->ClearEnchantment(EnchantmentSlot(slot));
                }
                uint32 const plainEntry = plain->GetEntry(), chargedEntry = charged->GetEntry();
                Ids const guids = { Raw(rolled), Raw(suffixed), Raw(plain), Raw(charged) };

                Transfer(p, guids, {});
                std::vector<VoidStorageSlot> const held = p->GetInventoryMgr().GetVoidStorage().Items();
                if (held.size() != guids.size())
                {
                    return Judge("withdraw", false, "stored " + Num(held.size()) + ", " + Answers());
                }

                Ids ids;
                for (VoidStorageSlot const& entry : held)
                {
                    ids.push_back(entry.item.id);
                }
                Transfer(p, {}, ids);
                bool const empty = p->GetInventoryMgr().GetVoidStorage().Count() == 0 && p->GetMoney() == 0;
                std::string body = Judge("withdraw", empty && Changed({}, ids),
                                         "stored " + Num(p->GetInventoryMgr().GetVoidStorage().Count()) + ", money " +
                                         Num(p->GetMoney()) + ", " + Answers());

                uint32 back = 0, factored = 0, bare = 0, full = 0, others = 0;
                for (uint8 slot = INVENTORY_SLOT_ITEM_START; slot < INVENTORY_SLOT_ITEM_END; ++slot)
                {
                    Item* item = p->GetInventoryMgr().GetItemByPos(INVENTORY_SLOT_BAG_0, slot);
                    if (!item || !item->IsSoulBound() || item->GetEnchantmentId(PERM_ENCHANTMENT_SLOT) ||
                        item->GetUInt32Value(ITEM_FIELD_DURABILITY) != item->GetUInt32Value(ITEM_FIELD_MAXDURABILITY) ||
                        !item->HasMaxCharges())
                    {
                        continue;
                    }
                    int32 const random = item->GetItemRandomPropertyId();
                    if (item->GetEntry() == kHammer && item->GetGuidValue(ITEM_FIELD_CREATOR) == p->GetObjectGuid())
                    {
                        back += random == int32(property) ? 1 : 0;
                    }
                    else if (item->GetEntry() == kHammer && random)
                    {
                        factored += random == suffix && item->GetItemSuffixFactor() == kFactor ? 1 : 0;
                    }
                    else if (item->GetEntry() == plainEntry)
                    {
                        bare += !random && !item->GetEnchantmentId(PROP_ENCHANTMENT_SLOT_0) ? 1 : 0;
                    }
                    else if (item->GetEntry() == chargedEntry)
                    {
                        ++full;
                    }
                }
                others = back + factored + bare + full;
                body += " | " + Judge("kept", others == 4 && back == 1 && factored == 1 && bare == 1 && full == 1,
                                      "property " + Num(back) + ", suffix " + Num(factored) + ", plain " + Num(bare) +
                                      " (item " + Num(plainEntry) + "), charged " + Num(full) + " (item " + Num(chargedEntry) + ")");
                return body;
            }

        private:
            /// A soulbound item of the first template that fits and may be deposited.
            static Item* BoundSuch(Player* p, bool (*fits)(ItemPrototype const&))
            {
                for (uint32 entry = 1; entry < 100000; ++entry)
                {
                    ItemPrototype const* proto = ObjectMgr::GetItemPrototype(entry);
                    if (!proto || entry == kHammer || !fits(*proto) || proto->Stackable != 1 || proto->MaxCount ||
                        proto->ItemLimitCategory || proto->Duration || proto->HolidayId || proto->Bonding == BIND_QUEST_ITEM ||
                        (proto->Flags & (ITEM_FLAG_LOOTABLE | ITEM_FLAG_CONJURED)) || proto->InventoryType == INVTYPE_BAG)
                    {
                        continue;
                    }
                    if (Item* item = Bound(p, entry))
                    {
                        return item;
                    }
                }
                return NULL;
            }
        };

        /// 3824: a swap moves an item to an empty slot or exchanges two; one that cannot be made is answered.
        class VoidSwap : public VoidScenario
        {
        public:
            VoidSwap() : VoidScenario("void-storage-swap", 3824) {}

        protected:
            std::string Run(Player* p) override
            {
                UnlockedFor(p, 0);
                uint64 const a = Seed(p, 0, kSeed + 11);
                uint64 const b = Seed(p, 1, kSeed + 12);
                VoidStorage& storage = p->GetInventoryMgr().GetVoidStorage();
                auto at = [&storage](uint64 id) { return storage.SlotOf(id).value_or(99); };
                auto seen = [this, &at, a, b]() { return "slots " + Num(at(a)) + "," + Num(at(b)) + ", " + Answers(); };

                Swap(p, a, 79);
                std::string body = Judge("to-empty", at(a) == 79 && at(b) == 1 && SwapAnswered(a, 79, 0, 0), seen());

                Swap(p, a, 1);
                body += " | " + Judge("exchange", at(a) == 1 && at(b) == 79 && SwapAnswered(a, 1, b, 79), seen());

                Swap(p, a, 1);
                body += " | " + Judge("same-slot", at(a) == 1 && SwapAnswered(a, 1, 0, 0), seen());

                Swap(p, a, 80);
                body += " | " + Judge("slot-80", at(a) == 1 && at(b) == 79 && SwapAnswered(0, 0, 0, 0), seen());

                Swap(p, 999, 2);
                body += " | " + Judge("unknown", storage.Count() == 2 && SwapAnswered(0, 0, 0, 0), seen());
                return body;
            }
        };

        /// 3825: what may not be deposited is refused whole, nothing taken and nothing paid.
        class VoidDepositRefusals : public VoidScenario
        {
        public:
            VoidDepositRefusals() : VoidScenario("void-storage-deposit-refusals", 3825) {}

        protected:
            std::string Run(Player* p) override
            {
                using namespace VoidStorageRules;
                UnlockedFor(p, 10000000);
                Item* good = Bound(p);
                Item* unbound = Give(p, kHammer);
                Item* stack = Bound(p, kBread);
                Item* damaged = Bound(p);
                Item* traded = Bound(p);
                Item* banked = Bound(p);
                Item* worn = p->GetInventoryMgr().GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_CHEST);
                Player* other = SpawnPlayer(VP.x, VP.y + 2.0f, Ground(VP.x, VP.y + 2.0f, VP.z), 0.0f);
                Item* foreign = other ? Bound(other) : NULL;

                uint16 bagPos = 0;
                Item* bag = p->CanEquipNewItem(NULL_SLOT, bagPos, kPouch, false) == EQUIP_ERR_OK ? p->EquipNewItem(bagPos, kPouch, true) : NULL;
                ItemPosCountVec inBag;
                Item* content = bag && p->CanStoreNewItem(uint8(bagPos & 255), NULL_SLOT, inBag, kHammer, 1) == EQUIP_ERR_OK
                                ? p->StoreNewItem(inBag, kHammer, true) : NULL;

                if (!good || !unbound || !stack || !damaged || !traded || !banked || !worn || !foreign || !content)
                {
                    return "refusals=INVALID(an item was not made)";
                }
                uint64 const goodId = Raw(good);
                uint64 const bankedId = Raw(banked);

                ItemPosCountVec bank;
                if (p->CanBankItem(NULL_BAG, NULL_SLOT, bank, banked, false) != EQUIP_ERR_OK)
                {
                    return "refusals=INVALID(no bank slot)";
                }
                p->RemoveItem(banked->GetBagSlot(), banked->GetSlot(), true);
                p->BankItem(bank, banked, true);
                if (!InventoryMgr::IsBankPos(banked->GetPos()))
                {
                    return "refusals=INVALID(the item did not reach the bank)";
                }
                worn->SetBinding(true);
                damaged->SetUInt32Value(ITEM_FIELD_DURABILITY, damaged->GetUInt32Value(ITEM_FIELD_MAXDURABILITY) - 1);

                // Each with a good item beside it, which must stay too.
                std::string body = Refused(p, "unbound", { goodId, Raw(unbound) }, {}, RESULT_INTERNAL_ERROR);
                body += " | " + Refused(p, "stack", { goodId, Raw(stack) }, {}, RESULT_INTERNAL_ERROR);
                body += " | " + Refused(p, "damaged", { goodId, Raw(damaged) }, {}, RESULT_INTERNAL_ERROR);
                if (!Offer(p, other, traded))
                {
                    return "refusals=INVALID(the item did not reach the trade)";
                }
                body += " | " + Refused(p, "in-trade", { goodId, Raw(traded) }, {}, RESULT_INTERNAL_ERROR);
                WorldPacket cancel(CMSG_CANCEL_TRADE, 0);
                opcodeTable[CMSG_CANCEL_TRADE].handler(*SessionOf(*p), cancel);
                body += " | " + Refused(p, "banked", { goodId, bankedId }, {}, RESULT_INTERNAL_ERROR);
                body += " | " + Refused(p, "equipped", { goodId, Raw(worn) }, {}, RESULT_INTERNAL_ERROR);
                body += " | " + Refused(p, "filled-bag", { goodId, Raw(bag) }, {}, RESULT_INTERNAL_ERROR);
                body += " | " + Refused(p, "foreign", { goodId, Raw(foreign) }, {}, RESULT_INTERNAL_ERROR);
                body += " | " + Refused(p, "twice", { goodId, goodId }, {}, RESULT_INTERNAL_ERROR);
                body += " | " + Refused(p, "ten", Ids(10, goodId), {}, RESULT_INTERNAL_ERROR);
                body += " | " + Refused(p, "nothing", {}, {}, RESULT_INTERNAL_ERROR);
                p->SetMoney(249999);
                body += " | " + Refused(p, "no-money", { goodId }, {}, RESULT_NOT_ENOUGH_MONEY);
                return body;
            }

        private:
            /// Opens a trade with `other` by the client's packets and puts the item in the slot that is not traded,
            /// which takes a soulbound one; true if the trade holds it.
            static bool Offer(Player* p, Player* other, Item const* item)
            {
                ObjectGuid const guid = other->GetObjectGuid();
                WorldPacket open(CMSG_INITIATE_TRADE, 9);
                open.WriteGuidMask<0, 3, 5, 1, 4, 6, 7, 2>(guid);
                open.WriteGuidBytes<7, 4, 3, 5, 1, 2, 6, 0>(guid);
                opcodeTable[CMSG_INITIATE_TRADE].handler(*SessionOf(*p), open);

                WorldPacket put(CMSG_SET_TRADE_ITEM, 3);
                put << uint8(item->GetSlot()) << uint8(TRADE_SLOT_NONTRADED) << uint8(item->GetBagSlot());
                opcodeTable[CMSG_SET_TRADE_ITEM].handler(*SessionOf(*p), put);
                return p->GetTradeData() && p->GetTradeData()->HasItem(item->GetObjectGuid());
            }
        };

        /// 3826: with no free bag slot a withdrawal is refused; a deposit in the same request frees one.
        class VoidBagsFull : public VoidScenario
        {
        public:
            VoidBagsFull() : VoidScenario("void-storage-bags-full", 3826) {}

        protected:
            std::string Run(Player* p) override
            {
                UnlockedFor(p, 250000);
                uint64 const id = Seed(p, 0, kSeed + 21);
                uint64 const other = Seed(p, 1, kSeed + 22);
                Item* last = NULL;
                while (Item* item = Bound(p))
                {
                    last = item;
                }
                if (!last)
                {
                    return "bags=INVALID(no room at all)";
                }
                uint64 const guid = Raw(last);
                uint32 const before = p->GetInventoryMgr().GetItemCount(kHammer);

                std::string body = Refused(p, "full", {}, { id }, VoidStorageRules::RESULT_BAGS_FULL);
                body += " | " + Refused(p, "one-slot-two-items", { guid }, { id, other }, VoidStorageRules::RESULT_BAGS_FULL);

                Transfer(p, { guid }, { id });
                VoidStorage const& storage = p->GetInventoryMgr().GetVoidStorage();
                bool const swapped = !Has(p, guid) && p->GetInventoryMgr().GetItemCount(kHammer) == before &&
                                     storage.Count() == 2 && !storage.SlotOf(id) && storage.SlotOf(other) && p->GetMoney() == 0;
                std::vector<VoidStorageSlot> added;
                if (VoidStorageItem const* item = storage.At(0))
                {
                    added.push_back({ 0, *item });
                }
                body += " | " + Judge("deposit-makes-room", swapped && Changed(added, { id }),
                                      "stored " + Num(storage.Count()) + ", money " + Num(p->GetMoney()) + ", " + Answers());
                return body;
            }
        };

        /// 3827: an 81st item is refused; a withdrawal in the same request makes its room.
        class VoidStorageFull : public VoidScenario
        {
        public:
            VoidStorageFull() : VoidScenario("void-storage-full", 3827) {}

        protected:
            std::string Run(Player* p) override
            {
                UnlockedFor(p, 500000);
                for (uint32 slot = 0; slot < VoidStorage::SLOTS; ++slot)
                {
                    Seed(p, slot, kSeed + 1000 + slot);
                }
                Item* item = Bound(p);
                if (!item)
                {
                    return "full=INVALID(no room)";
                }
                uint64 const guid = Raw(item);

                std::string body = Refused(p, "full", { guid }, {}, VoidStorageRules::RESULT_STORAGE_FULL);

                Transfer(p, { guid }, { kSeed + 1005 });
                VoidStorage const& storage = p->GetInventoryMgr().GetVoidStorage();
                bool const swapped = !Has(p, guid) && storage.Count() == VoidStorage::SLOTS && !storage.SlotOf(kSeed + 1005) &&
                                     p->GetMoney() == 250000;
                std::vector<VoidStorageSlot> added;
                if (VoidStorageItem const* kept = storage.At(5))
                {
                    added.push_back({ 5, *kept });
                }
                body += " | " + Judge("room-made", swapped && Changed(added, { kSeed + 1005 }),
                                      "stored " + Num(storage.Count()) + ", money " + Num(p->GetMoney()) + ", " + Answers());
                return body;
            }
        };

        /// 3828: a withdrawal of what is not held, one id twice, ten of them, and requests to a creature that is no
        /// keeper or a keeper out of reach.
        class VoidWithdrawRefusals : public VoidScenario
        {
        public:
            VoidWithdrawRefusals() : VoidScenario("void-storage-withdraw-refusals", 3828) {}

        protected:
            std::string Run(Player* p) override
            {
                using namespace VoidStorageRules;
                UnlockedFor(p, 0);
                Ids ids;
                for (uint32 slot = 0; slot < 10; ++slot)
                {
                    ids.push_back(Seed(p, slot, kSeed + 31 + slot));
                }

                std::string body = Refused(p, "unknown", {}, { ids[0], 999 }, RESULT_INTERNAL_ERROR);
                body += " | " + Refused(p, "twice", {}, { ids[0], ids[0] }, RESULT_INTERNAL_ERROR);
                body += " | " + Refused(p, "ten", {}, ids, RESULT_INTERNAL_ERROR);

                Creature* wolf = Spawn(kWolf, VP.x - 2.0f, VP.y, VP.z, 0.0f);
                Creature* distant = Spawn(kKeeper, VP.x + 40.0f, VP.y, VP.z, 0.0f);
                for (Creature* npc : { wolf, distant })
                {
                    char const* name = npc == wolf ? "wrong-npc" : "far-npc";
                    if (!npc)
                    {
                        body += std::string(" | ") + name + "=INVALID(spawn failed)";
                        continue;
                    }
                    Transfer(p, {}, { ids[0] }, npc->GetObjectGuid());
                    bool const refused = Result(RESULT_INTERNAL_ERROR) && p->GetInventoryMgr().GetVoidStorage().Count() == 10;
                    Query(p, npc->GetObjectGuid());
                    body += " | " + Judge(name, refused && Failed(), Answers() + ", stored " + Num(p->GetInventoryMgr().GetVoidStorage().Count()));
                }
                return body;
            }
        };
    }

    void RegisterVoidStorageScenarios(Runner& r)
    {
        r.Register(new VoidUnlock());
        r.Register(new VoidLocked());
        r.Register(new VoidDeposit());
        r.Register(new VoidWithdraw());
        r.Register(new VoidSwap());
        r.Register(new VoidDepositRefusals());
        r.Register(new VoidBagsFull());
        r.Register(new VoidStorageFull());
        r.Register(new VoidWithdrawRefusals());
    }
}
