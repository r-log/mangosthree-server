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
 * @file ScenariosTransmog.cpp
 * @brief The scenarios of transmogrification (3810 to 3819): CMSG_TRANSMOGRIFY_ITEMS as the 4.3.4 client writes it,
 * handed to the row of the opcode table, at a real transmogrifier (54442 or 54473), by a level 85 human warrior.
 */

#include "Harness/Scenario.h"
#include "Harness/Harness.h"
#include "data/world/ObjectMgr.h"
#include "entities/corpse/Corpse.h"
#include "entities/creature/Creature.h"
#include "entities/item/Item.h"
#include "entities/item/Transmogrification.h"
#include "entities/player/Player.h"
#include "entities/player/interaction/TradeData.h"
#include "entities/player/inventory/InventoryMgr.h"
#include "persistence/characters/inventory/ItemRepository.h"
#include "session/OpcodeTable.h"
#include "session/WorldSession.h"
#include "entities/unit/UnitAuras.h"
#include "Opcodes.h"
#include "WorldPacket.h"

#include <cstring>
#include <functional>
#include <set>
#include <sstream>
#include <string>
#include <vector>

namespace Harness
{
    namespace
    {
        const Pt TP = { -3122.6f, -261.3f, 46.0f };

        uint32 const kSwordSubclass = 7;                    // one-handed swords
        uint64 const kPurse = 100000000;                    // 10,000 gold

        std::string N(uint64 v) { return std::to_string(v); }

        std::string Judge(char const* name, bool ok, std::string const& seen)
        {
            return std::string(name) + (ok ? "=OK(" : "=BUG(") + seen + ")";
        }

        /// One slot of a request, as the client fills it: both zero to undo.
        struct Ask
        {
            uint32 itemId;
            ObjectGuid source;
            uint32 slot;
        };

        /// The template of an item a warrior can use, that takes and gives appearances: stats on the template, no
        /// random property, no flag against it.
        bool Plain(ItemPrototype const& proto, uint32 bonding = BIND_WHEN_EQUIPPED)
        {
            return proto.Quality >= 2 && proto.Quality <= 4 && proto.ItemStat[0].ItemStatValue > 0 &&
                   !proto.ScalingStatDistribution && !proto.RandomProperty && !proto.RandomSuffix && !proto.MaxCount &&
                   !proto.Duration && !proto.RequiredSkill && !proto.RequiredReputationFaction && !proto.RequiredSpell &&
                   proto.RequiredLevel <= 85 && proto.Bonding == bonding &&
                   !(proto.Flags2 & (ITEM_FLAG2_HORDE_ONLY | ITEM_FLAG2_ALLIANCE_ONLY |
                                     ITEM_FLAG2_CANNOT_BE_TRANSMOGRIFIED | ITEM_FLAG2_CANNOT_TRANSMOGRIFY_OTHERS));
        }

        bool Chest(ItemPrototype const& proto, uint32 subClass)
        {
            return proto.Class == ITEM_CLASS_ARMOR && proto.SubClass == subClass && proto.InventoryType == INVTYPE_CHEST;
        }

        bool MailChest(ItemPrototype const& proto) { return Plain(proto) && Chest(proto, ITEM_SUBCLASS_ARMOR_MAIL); }

        bool Sword(ItemPrototype const& proto)
        {
            return Plain(proto) && proto.Class == ITEM_CLASS_WEAPON && proto.SubClass == kSwordSubclass &&
                   proto.InventoryType == INVTYPE_WEAPON;
        }

        // what a change costs: the worn item's sell price, at least a gold piece
        uint64 const kMinimum = 10000;

        bool DearMailChest(ItemPrototype const& proto) { return MailChest(proto) && proto.SellPrice > kMinimum; }
        bool DearSword(ItemPrototype const& proto) { return Sword(proto) && proto.SellPrice > kMinimum; }
        bool CheapSword(ItemPrototype const& proto)
        {
            return Sword(proto) && proto.SellPrice > 0 && proto.SellPrice < kMinimum;
        }

        bool Neck(ItemPrototype const& proto)
        {
            return Plain(proto) && proto.Class == ITEM_CLASS_ARMOR && proto.InventoryType == INVTYPE_NECK;
        }

        /// A legendary one-handed sword that is a good source but for its quality.
        bool LegendarySword(ItemPrototype const& proto)
        {
            return proto.Quality == ITEM_QUALITY_LEGENDARY && proto.Class == ITEM_CLASS_WEAPON &&
                   proto.SubClass == kSwordSubclass && proto.InventoryType == INVTYPE_WEAPON && proto.RequiredLevel <= 85 &&
                   Transmogrification::ItemHasStats(proto, 0) && !(proto.Flags2 & ITEM_FLAG2_HORDE_ONLY);
        }

        /// What the rules say of the source on the worn item, the source taken as `proto`.
        bool Fitting(ItemPrototype const& proto, Item const* worn)
        {
            Transmogrification::Look source;
            source.proto = &proto;
            source.hasStats = Transmogrification::ItemHasStats(proto, 0);
            Transmogrification::Look target;
            target.proto = worn->GetProto();
            target.hasStats = Transmogrification::ItemHasStats(*target.proto, worn->GetItemRandomPropertyId());
            target.soulbound = worn->IsSoulBound();
            return Transmogrification::CanTransmogrify(source, target) == Transmogrification::Refusal::None;
        }

        class TransmogScenario : public Scenario
        {
        public:
            TransmogScenario(char const* name, int order) : Scenario(name, order) {}
            bool UsesPlayer() const override { return true; }

        protected:
            typedef std::function<bool(ItemPrototype const&)> Fits;

            /// The warrior, his chest and hands bare, with money. NULL, and the verdict given, when setup fails.
            Player* Stand(float offset = 0.0f)
            {
                Player* p = SpawnPlayer(TP.x + offset, TP.y, Ground(TP.x + offset, TP.y, TP.z), 0.0f, CLASS_WARRIOR);
                StagePlan plan;
                plan.level = 85;
                plan.spells = { 201, 197, 196, 198, 199, 202, 674, 750 };   // weapons, dual wield, plate
                if (!p || !StagePlayer(*p, plan))
                {
                    Verdict("setup=INVALID(spawn or stage failed)");
                    return NULL;
                }
                for (uint8 slot : { EQUIPMENT_SLOT_CHEST, EQUIPMENT_SLOT_MAINHAND, EQUIPMENT_SLOT_OFFHAND })
                {
                    if (p->GetInventoryMgr().GetItemByPos(INVENTORY_SLOT_BAG_0, slot))
                    {
                        p->DestroyItem(INVENTORY_SLOT_BAG_0, slot, true);
                    }
                }
                p->SetMoney(kPurse);
                return p;
            }

            /// A transmogrifier beside him that he can interact with.
            ObjectGuid Transmogrifier(Player* p)
            {
                for (uint32 entry : { 54442u, 54473u })
                {
                    Creature* npc = Spawn(entry, TP.x + 2.0f, TP.y, Ground(TP.x + 2.0f, TP.y, TP.z), 3.14159f);
                    if (npc && p->GetNPCIfCanInteractWith(npc->GetObjectGuid(), UNIT_NPC_FLAG_TRANSMOGRIFIER))
                    {
                        return npc->GetObjectGuid();
                    }
                }
                return ObjectGuid();
            }

            /// A new item of the first template that fits and has a look not used yet: worn, or in his bags.
            /// `usable` false asks for one he cannot use.
            Item* Give(Player* p, Fits const& fits, bool worn, bool usable = true)
            {
                for (uint32 id = 1; id < 100000; ++id)
                {
                    ItemPrototype const* proto = ObjectMgr::GetItemPrototype(id);
                    if (!proto || !fits(*proto) || m_looks.count(proto->DisplayInfoID))
                    {
                        continue;
                    }
                    Item* item = NULL;
                    if (worn)
                    {
                        uint16 dest = 0;
                        if (p->CanEquipNewItem(NULL_SLOT, dest, id, false) == EQUIP_ERR_OK)
                        {
                            item = p->EquipNewItem(dest, id, true);
                        }
                    }
                    else
                    {
                        ItemPosCountVec dest;
                        if (p->CanStoreNewItem(NULL_BAG, NULL_SLOT, dest, id, 1) == EQUIP_ERR_OK)
                        {
                            item = p->StoreNewItem(dest, id, true);
                        }
                        if (item && (p->CanUseItem(item, false) == EQUIP_ERR_OK) != usable)
                        {
                            p->DestroyItem(item->GetBagSlot(), item->GetSlot(), true);
                            item = NULL;
                        }
                    }
                    if (item)
                    {
                        m_looks.insert(proto->DisplayInfoID);
                        return item;
                    }
                }
                return NULL;
            }

            static void Send(Player* p, ObjectGuid npc, std::vector<Ask> const& asks)
            {
                WorldPacket packet(CMSG_TRANSMOGRIFY_ITEMS, 64);
                packet.WriteBits(uint32(asks.size()), 22);
                for (Ask const& ask : asks)
                {
                    packet.WriteGuidMask<0, 5, 6, 2, 3, 7, 4, 1>(ask.source);
                }
                packet.WriteGuidMask<7, 3, 5, 6, 1, 4, 0, 2>(npc);
                packet.FlushBits();
                for (Ask const& ask : asks)
                {
                    packet << uint32(ask.itemId);
                    packet.WriteGuidBytes<1, 5, 0, 4, 6, 7, 3, 2>(ask.source);
                    packet << uint32(ask.slot);
                }
                packet.WriteGuidBytes<7, 2, 5, 4, 3, 1, 6, 0>(npc);
                opcodeTable[CMSG_TRANSMOGRIFY_ITEMS].handler(*SessionOf(*p), packet);
            }

            static Ask Use(Item const* source, uint32 slot) { return { source->GetEntry(), source->GetObjectGuid(), slot }; }
            static Ask Undo(uint32 slot) { return { 0, ObjectGuid(), slot }; }

            static uint32 Look(Item const* item) { return item->GetEnchantmentId(TRANSMOGRIFY_ENCHANTMENT_SLOT); }
            static uint32 Shown(Player const* p, uint32 slot)
            {
                return p->GetUInt32Value(PLAYER_VISIBLE_ITEM_1_ENTRYID + slot * 2);
            }
            /// The primary stats, armour, health and attack power, which no look may change.
            static std::string StatsOf(Player const* p)
            {
                std::ostringstream ss;
                for (int stat = STAT_STRENGTH; stat < MAX_STATS; ++stat)
                {
                    ss << p->GetStat(Stats(stat)) << "/";
                }
                ss << p->GetArmor() << "/" << p->GetMaxHealth() << "/" << p->GetTotalAttackPowerValue(BASE_ATTACK);
                return ss.str();
            }

            /// The verdict of a request that must be refused: no money gone, no look on the worn items, the source
            /// still unbound.
            std::string Refused(char const* name, Player* p, ObjectGuid npc, std::vector<Ask> const& asks,
                                std::vector<Item*> const& worn, Item const* source)
            {
                uint64 const before = p->GetMoney();
                bool const bound = source && source->IsSoulBound();
                Send(p, npc, asks);
                bool untouched = p->GetMoney() == before && (!source || source->IsSoulBound() == bound);
                for (Item const* item : worn)
                {
                    untouched = untouched && !Look(item) && Shown(p, item->GetSlot()) == item->GetEntry();
                }
                return Judge(name, untouched, "charged " + N(before - p->GetMoney()));
            }

        private:
            std::set<uint32> m_looks;
        };

        /// 3810: two slots changed by one request cost the sum of the worn items' prices; each worn item holds its
        /// source's entry in enchantment slot 9 and shows it, both are bound, and no stat moves.
        class Change : public TransmogScenario
        {
        public:
            Change() : TransmogScenario("transmog-change-look", 3810) {}

            void Prepare() override
            {
                Player* p = Stand();
                if (!p) { return; }
                ObjectGuid const npc = Transmogrifier(p);
                Item* chest = Give(p, DearMailChest, true);
                Item* chestLook = Give(p, MailChest, false);
                Item* sword = Give(p, CheapSword, true);
                Item* swordLook = Give(p, Sword, false);
                if (!npc || !chest || !chestLook || !sword || !swordLook)
                {
                    Verdict("setup=INVALID(no transmogrifier or items)");
                    return;
                }
                bool const unbound = !chestLook->IsSoulBound() && !swordLook->IsSoulBound();
                std::string const stats = StatsOf(p);
                // the chest sells for more than the minimum, the sword for less
                uint64 const price = chest->GetProto()->SellPrice + 10000;
                Send(p, npc, { Use(chestLook, EQUIPMENT_SLOT_CHEST), Use(swordLook, EQUIPMENT_SLOT_MAINHAND) });
                uint64 const paid = kPurse - p->GetMoney();
                std::string const others = SeenByOthers(p, chest, chestLook, sword, swordLook);
                Verdict(Judge("cost", paid == price, "paid " + N(paid) + " of " + N(price)) + " | " + others + " | " +
                        Judge("slot9", Look(chest) == chestLook->GetEntry() && Look(sword) == swordLook->GetEntry(),
                              N(Look(chest)) + "," + N(Look(sword))) + " | " +
                        Judge("shown", Shown(p, EQUIPMENT_SLOT_CHEST) == chestLook->GetEntry() &&
                                       Shown(p, EQUIPMENT_SLOT_MAINHAND) == swordLook->GetEntry(),
                              N(Shown(p, EQUIPMENT_SLOT_CHEST)) + "," + N(Shown(p, EQUIPMENT_SLOT_MAINHAND))) + " | " +
                        Judge("bound", unbound && chestLook->IsSoulBound() && swordLook->IsSoulBound() && chest->IsSoulBound(),
                              "the sources unbound before " + N(unbound)) + " | " +
                        Judge("stats", StatsOf(p) == stats, stats + " then " + StatsOf(p)));
            }

        private:
            static void Heard(void* context, WorldPacket const& packet)
            {
                if (packet.GetOpcode() == SMSG_MIRRORIMAGE_DATA && packet.size())
                {
                    static_cast<Change*>(context)->m_image.assign(packet.contents(), packet.contents() + packet.size());
                }
            }

            /// The chest display of the player's mirror image (Clone Caster, 45204, on a creature beside him) and the
            /// chest and main hand fields of a body of his. The body is not saved or added to the world.
            std::string SeenByOthers(Player* p, Item const* chest, Item const* chestLook, Item const* sword,
                                     Item const* swordLook)
            {
                Creature* image = Spawn(54441, TP.x - 2.0f, TP.y, Ground(TP.x - 2.0f, TP.y, TP.z), 0.0f);
                if (!image)
                {
                    return "image=INVALID(no creature)";
                }
                p->CastSpell(image, 45204, true);
                SessionOf(*p)->SetSocketlessSink(&Change::Heard, this);
                WorldPacket ask(CMSG_GET_MIRRORIMAGE_DATA, 12);
                ask << image->GetObjectGuid() << uint32(0);
                opcodeTable[CMSG_GET_MIRRORIMAGE_DATA].handler(*SessionOf(*p), ask);
                SessionOf(*p)->SetSocketlessSink(nullptr, nullptr);

                // the packet ends with eleven display ids, from the head: the chest is the fourth
                uint32 shown = 0;
                if (m_image.size() >= 11 * sizeof(uint32))
                {
                    std::memcpy(&shown, &m_image[m_image.size() - 8 * sizeof(uint32)], sizeof(uint32));
                }

                Corpse body;
                body.Create(1);
                for (uint8 slot : { EQUIPMENT_SLOT_CHEST, EQUIPMENT_SLOT_MAINHAND })
                {
                    if (Item const* item = p->GetInventoryMgr().GetItemByPos(INVENTORY_SLOT_BAG_0, slot))
                    {
                        body.SetEquipment(slot, *item);
                    }
                }
                uint32 const onChest = body.GetUInt32Value(CORPSE_FIELD_ITEM + EQUIPMENT_SLOT_CHEST);
                uint32 const inHand = body.GetUInt32Value(CORPSE_FIELD_ITEM + EQUIPMENT_SLOT_MAINHAND);
                auto field = [](Item const* look)
                {
                    return look->GetProto()->DisplayInfoID | (look->GetProto()->InventoryType << 24);
                };
                return Judge("image", shown == chestLook->GetProto()->DisplayInfoID &&
                                      shown != chest->GetProto()->DisplayInfoID, "shows " + N(shown)) + " | " +
                       Judge("corpse", onChest == field(chestLook) && inHand == field(swordLook) && inHand != field(sword),
                             N(onChest) + "," + N(inHand));
            }

            std::vector<uint8> m_image;
        };

        /// 3811: undo is free and brings the old look back, stats unmoved; an undo of an item with no look is refused.
        class UndoLook : public TransmogScenario
        {
        public:
            UndoLook() : TransmogScenario("transmog-undo", 3811) {}

            void Prepare() override
            {
                Player* p = Stand();
                if (!p) { return; }
                ObjectGuid const npc = Transmogrifier(p);
                Item* chest = Give(p, MailChest, true);
                Item* chestLook = Give(p, MailChest, false);
                Item* sword = Give(p, Sword, true);
                if (!npc || !chest || !chestLook || !sword)
                {
                    Verdict("setup=INVALID(no transmogrifier or items)");
                    return;
                }
                std::string const stats = StatsOf(p);
                Send(p, npc, { Use(chestLook, EQUIPMENT_SLOT_CHEST) });
                bool const changed = Look(chest) == chestLook->GetEntry();
                uint64 const before = p->GetMoney();
                Send(p, npc, { Undo(EQUIPMENT_SLOT_CHEST) });
                std::string const undone = Judge("undo", changed && !Look(chest) && p->GetMoney() == before &&
                                                         Shown(p, EQUIPMENT_SLOT_CHEST) == chest->GetEntry(),
                                                 "changed " + N(changed) + ", paid " + N(before - p->GetMoney()) + ", shows " +
                                                 N(Shown(p, EQUIPMENT_SLOT_CHEST)));
                std::string const same = Judge("stats", StatsOf(p) == stats, stats + " then " + StatsOf(p));
                Verdict(undone + " | " + same + " | " +
                        Refused("undoNothing", p, npc, { Undo(EQUIPMENT_SLOT_MAINHAND) }, { chest, sword }, NULL));
            }
        };

        /// 3812: the look stays over an unequip and an equip. The harness player is never saved, so a relog is played
        /// on the item alone: its saved data string loaded into a new item, which the visible field then reads.
        class KeptLook : public TransmogScenario
        {
        public:
            KeptLook() : TransmogScenario("transmog-look-kept", 3812) {}

            void Prepare() override
            {
                Player* p = Stand();
                if (!p) { return; }
                ObjectGuid const npc = Transmogrifier(p);
                Item* chest = Give(p, MailChest, true);
                Item* chestLook = Give(p, MailChest, false);
                if (!npc || !chest || !chestLook)
                {
                    Verdict("setup=INVALID(no transmogrifier or items)");
                    return;
                }
                uint32 const look = chestLook->GetEntry();
                Send(p, npc, { Use(chestLook, EQUIPMENT_SLOT_CHEST) });

                uint16 const worn = chest->GetPos();
                ItemPosCountVec dest;
                if (p->CanStoreItem(NULL_BAG, NULL_SLOT, dest, chest, false) != EQUIP_ERR_OK || dest.empty())
                {
                    Verdict("setup=INVALID(no room to unequip)");
                    return;
                }
                uint16 const bagged = dest[0].pos;
                p->SwapItem(worn, bagged);
                uint32 const off = Shown(p, EQUIPMENT_SLOT_CHEST);
                p->SwapItem(bagged, worn);
                std::string const again = Judge("reequip", off == 0 && Shown(p, EQUIPMENT_SLOT_CHEST) == look &&
                                                           Look(chest) == look,
                                                "shown off " + N(off) + ", on " + N(Shown(p, EQUIPMENT_SLOT_CHEST)));

                std::ostringstream data;
                for (uint16 i = 0; i < chest->GetValuesCount(); ++i)
                {
                    data << chest->GetUInt32Value(i) << " ";
                }
                ItemInstanceRow row;
                row.data = data.str();
                Item* loaded = new Item;
                bool const ok = loaded->LoadFromDB(chest->GetGUIDLow(), row, p->GetObjectGuid());
                p->SetVisibleItemSlot(EQUIPMENT_SLOT_CHEST, loaded);
                uint32 const after = Shown(p, EQUIPMENT_SLOT_CHEST);
                p->SetVisibleItemSlot(EQUIPMENT_SLOT_CHEST, chest);
                std::string const reload = Judge("reload", ok && Look(loaded) == look && after == look,
                                                 "slot 9 " + N(Look(loaded)) + ", shown " + N(after));
                delete loaded;
                Verdict(again + " | " + reload);
            }
        };

        /// 3813: a legendary source, a source of another armour type and a source he cannot use are refused.
        class RefusedSources : public TransmogScenario
        {
        public:
            RefusedSources() : TransmogScenario("transmog-refused-sources", 3813) {}

            void Prepare() override
            {
                Player* p = Stand();
                if (!p) { return; }
                ObjectGuid const npc = Transmogrifier(p);
                Item* chest = Give(p, MailChest, true);
                Item* sword = Give(p, Sword, true);
                Item* legendary = Give(p, LegendarySword, false);
                Item* cloth = Give(p, [](ItemPrototype const& proto)
                {
                    return Plain(proto) && Chest(proto, ITEM_SUBCLASS_ARMOR_CLOTH);
                }, false);
                Item* barred = Give(p, [](ItemPrototype const& proto)
                {
                    // an item of some classes only binds when it is picked up
                    return Plain(proto, BIND_WHEN_PICKED_UP) && Chest(proto, ITEM_SUBCLASS_ARMOR_MAIL) &&
                           !(proto.AllowableClass & (1 << (CLASS_WARRIOR - 1)));
                }, false, false);
                if (!npc || !chest || !sword || !legendary || !cloth || !barred)
                {
                    Verdict("setup=INVALID(there: npc " + std::to_string(bool(npc)) + ", chest " + std::to_string(chest != NULL) +
                            ", sword " + std::to_string(sword != NULL) + ", legendary " + std::to_string(legendary != NULL) +
                            ", cloth " + std::to_string(cloth != NULL) + ", barred " + std::to_string(barred != NULL) + ")");
                    return;
                }
                // only its quality, and the flag every legendary weapon carries with it, may refuse the sword
                ItemPrototype epic = *legendary->GetProto();
                epic.Quality = ITEM_QUALITY_EPIC;
                epic.Flags2 &= ~uint32(ITEM_FLAG2_CANNOT_TRANSMOGRIFY_OTHERS);
                if (!Fitting(epic, sword))
                {
                    Verdict("setup=INVALID(the legendary source fails another rule)");
                    return;
                }
                std::vector<Item*> const worn = { chest, sword };
                Verdict(Refused("legendary", p, npc, { Use(legendary, EQUIPMENT_SLOT_MAINHAND) }, worn, legendary) + " | " +
                        Refused("armourType", p, npc, { Use(cloth, EQUIPMENT_SLOT_CHEST) }, worn, cloth) + " | " +
                        Refused("cannotUse", p, npc, { Use(barred, EQUIPMENT_SLOT_CHEST) }, worn, barred));
            }
        };

        /// 3814: an entry whose item id is not the guid's item, a made-up guid, another player's item and a guid
        /// without an item id are refused.
        class FalseItems : public TransmogScenario
        {
        public:
            FalseItems() : TransmogScenario("transmog-false-items", 3814) {}

            void Prepare() override
            {
                Player* p = Stand();
                Player* other = p ? Stand(3.0f) : NULL;
                if (!other) { return; }
                ObjectGuid const npc = Transmogrifier(p);
                Item* chest = Give(p, MailChest, true);
                Item* own = Give(p, MailChest, false);
                Item* theirs = Give(other, MailChest, false);
                if (!npc || !chest || !own || !theirs)
                {
                    Verdict("setup=INVALID(no transmogrifier or items)");
                    return;
                }
                ObjectGuid const made(HIGHGUID_ITEM, uint32(0x00FFFFF0));
                std::vector<Item*> const worn = { chest };
                uint32 const slot = EQUIPMENT_SLOT_CHEST;
                Verdict(Refused("wrongId", p, npc, { { theirs->GetEntry(), own->GetObjectGuid(), slot } }, worn, own) + " | " +
                        Refused("madeUp", p, npc, { { own->GetEntry(), made, slot } }, worn, own) + " | " +
                        Refused("theirs", p, npc, { Use(theirs, slot) }, worn, theirs) + " | " +
                        Refused("noId", p, npc, { { 0, own->GetObjectGuid(), slot } }, worn, own));
            }
        };

        /// 3815: the same slot twice, a slot that takes no appearance, a slot with nothing worn and more entries than
        /// there are slots refuse the whole request.
        class FalseSlots : public TransmogScenario
        {
        public:
            FalseSlots() : TransmogScenario("transmog-false-slots", 3815) {}

            void Prepare() override
            {
                Player* p = Stand();
                if (!p) { return; }
                ObjectGuid const npc = Transmogrifier(p);
                Item* chest = Give(p, MailChest, true);
                Item* own = Give(p, MailChest, false);
                Item* neck = Give(p, Neck, true);
                Item* neckLook = Give(p, Neck, false);
                if (!npc || !chest || !own || !neck || !neckLook || !Fitting(*neckLook->GetProto(), neck))
                {
                    Verdict("setup=INVALID(no transmogrifier or items)");
                    return;
                }
                std::vector<Item*> const worn = { chest, neck };
                Ask const good = Use(own, EQUIPMENT_SLOT_CHEST);
                // a slot past 255 reaches the worn chest where only its low byte is read
                Verdict(Refused("twice", p, npc, { good, good }, worn, own) + " | " +
                        Refused("neck", p, npc, { good, Use(neckLook, EQUIPMENT_SLOT_NECK) }, worn, neckLook) + " | " +
                        Refused("farSlot", p, npc, { Use(own, 256 + EQUIPMENT_SLOT_CHEST) }, worn, own) + " | " +
                        Refused("bare", p, npc, { good, Use(own, EQUIPMENT_SLOT_MAINHAND) }, worn, own) + " | " +
                        Refused("thirteen", p, npc, std::vector<Ask>(13, good), worn, own));
            }
        };

        /// 3816: money for one of two changes pays neither.
        class TooPoor : public TransmogScenario
        {
        public:
            TooPoor() : TransmogScenario("transmog-too-little-money", 3816) {}

            void Prepare() override
            {
                Player* p = Stand();
                if (!p) { return; }
                ObjectGuid const npc = Transmogrifier(p);
                Item* chest = Give(p, DearMailChest, true);
                Item* chestLook = Give(p, MailChest, false);
                Item* sword = Give(p, CheapSword, true);
                Item* swordLook = Give(p, Sword, false);
                if (!npc || !chest || !chestLook || !sword || !swordLook)
                {
                    Verdict("setup=INVALID(no transmogrifier or items)");
                    return;
                }
                p->SetMoney(chest->GetProto()->SellPrice + 10000 - 1);
                Verdict(Refused("sum", p, npc, { Use(chestLook, EQUIPMENT_SLOT_CHEST), Use(swordLook, EQUIPMENT_SLOT_MAINHAND) },
                                { chest, sword }, chestLook));
            }
        };

        /// 3817: an npc without the flag, here the reforger, and a guid of no creature serve nothing.
        class WrongNpc : public TransmogScenario
        {
        public:
            WrongNpc() : TransmogScenario("transmog-wrong-npc", 3817) {}

            void Prepare() override
            {
                Player* p = Stand();
                if (!p) { return; }
                Creature* reforger = Spawn(54441, TP.x + 2.0f, TP.y, Ground(TP.x + 2.0f, TP.y, TP.z), 3.14159f);
                Item* chest = Give(p, MailChest, true);
                Item* own = Give(p, MailChest, false);
                if (!reforger || !chest || !own)
                {
                    Verdict("setup=INVALID(no reforger or items)");
                    return;
                }
                // the reforger is in reach and serves him: only the flag can refuse it
                if (!p->GetNPCIfCanInteractWith(reforger->GetObjectGuid(), UNIT_NPC_FLAG_NONE) ||
                    reforger->HasFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_TRANSMOGRIFIER))
                {
                    Verdict("setup=INVALID(the reforger is out of reach or transmogrifies)");
                    return;
                }
                std::vector<Ask> const asks = { Use(own, EQUIPMENT_SLOT_CHEST) };
                Verdict(Refused("noFlag", p, reforger->GetObjectGuid(), asks, { chest }, own) + " | " +
                        Refused("noNpc", p, ObjectGuid(), asks, { chest }, own));
            }
        };

        /// 3818: the client lets one source be chosen for two slots, so both change and both are paid.
        class OneSourceTwice : public TransmogScenario
        {
        public:
            OneSourceTwice() : TransmogScenario("transmog-one-source-two-slots", 3818) {}

            void Prepare() override
            {
                Player* p = Stand();
                if (!p) { return; }
                ObjectGuid const npc = Transmogrifier(p);
                Item* main = Give(p, DearSword, true);
                Item* off = Give(p, CheapSword, true);
                Item* source = Give(p, Sword, false);
                if (!npc || !main || !off || !source || off->GetSlot() != EQUIPMENT_SLOT_OFFHAND)
                {
                    Verdict("setup=INVALID(no transmogrifier or two worn swords)");
                    return;
                }
                uint64 const price = main->GetProto()->SellPrice + 10000;
                Send(p, npc, { Use(source, EQUIPMENT_SLOT_MAINHAND), Use(source, EQUIPMENT_SLOT_OFFHAND) });
                Verdict(Judge("both", Look(main) == source->GetEntry() && Look(off) == source->GetEntry() &&
                                      kPurse - p->GetMoney() == price,
                              N(Look(main)) + "," + N(Look(off)) + ", paid " + N(kPurse - p->GetMoney())));
            }
        };

        /// 3819: a source in the bank or offered in a trade is refused, and so is a worn item offered for no trade.
        /// The trade is a real one with a second player, opened and filled by the trade packets.
        class SourceElsewhere : public TransmogScenario
        {
        public:
            SourceElsewhere() : TransmogScenario("transmog-source-elsewhere", 3819) {}

            void Prepare() override
            {
                Player* p = Stand();
                Player* other = p ? Stand(3.0f) : NULL;
                if (!other) { return; }
                ObjectGuid const npc = Transmogrifier(p);
                Item* chest = Give(p, MailChest, true);
                Item* own = Give(p, MailChest, false);
                if (!npc || !chest || !own)
                {
                    Verdict("setup=INVALID(no transmogrifier or items)");
                    return;
                }

                if (!Offer(p, other, 0, own))
                {
                    Verdict("setup=INVALID(the source did not reach the trade)");
                    return;
                }
                std::string const traded = Refused("inTrade", p, npc, { Use(own, EQUIPMENT_SLOT_CHEST) }, { chest }, own);
                CancelTrade(p);

                if (!Offer(p, other, TRADE_SLOT_NONTRADED, chest))
                {
                    Verdict("setup=INVALID(the worn item did not reach the trade)");
                    return;
                }
                std::string const worn = Refused("wornInTrade", p, npc, { Use(own, EQUIPMENT_SLOT_CHEST) }, { chest }, own);
                CancelTrade(p);

                p->SwapItem(own->GetPos(), uint16((INVENTORY_SLOT_BAG_0 << 8) | BANK_SLOT_ITEM_START));
                if (!InventoryMgr::IsBankPos(own->GetPos()))
                {
                    Verdict("setup=INVALID(the source did not reach the bank)");
                    return;
                }
                Verdict(traded + " | " + worn + " | " +
                        Refused("inBank", p, npc, { Use(own, EQUIPMENT_SLOT_CHEST) }, { chest }, own));
            }

        private:
            /// Opens a trade with `other` and puts the item in the trade slot; true if the trade holds it.
            static bool Offer(Player* p, Player* other, uint8 tradeSlot, Item const* item)
            {
                ObjectGuid const guid = other->GetObjectGuid();
                WorldPacket open(CMSG_INITIATE_TRADE, 9);
                open.WriteGuidMask<0, 3, 5, 1, 4, 6, 7, 2>(guid);
                open.WriteGuidBytes<7, 4, 3, 5, 1, 2, 6, 0>(guid);
                opcodeTable[CMSG_INITIATE_TRADE].handler(*SessionOf(*p), open);

                WorldPacket put(CMSG_SET_TRADE_ITEM, 3);
                put << uint8(item->GetSlot()) << uint8(tradeSlot) << uint8(item->GetBagSlot());
                opcodeTable[CMSG_SET_TRADE_ITEM].handler(*SessionOf(*p), put);
                return p->GetTradeData() && p->GetTradeData()->HasItem(item->GetObjectGuid());
            }

            static void CancelTrade(Player* p)
            {
                WorldPacket cancel(CMSG_CANCEL_TRADE, 0);
                opcodeTable[CMSG_CANCEL_TRADE].handler(*SessionOf(*p), cancel);
            }
        };
    }

    void RegisterTransmogScenarios(Runner& r)
    {
        r.Register(new Change());
        r.Register(new UndoLook());
        r.Register(new KeptLook());
        r.Register(new RefusedSources());
        r.Register(new FalseItems());
        r.Register(new FalseSlots());
        r.Register(new TooPoor());
        r.Register(new WrongNpc());
        r.Register(new OneSourceTwice());
        r.Register(new SourceElsewhere());
    }
}
