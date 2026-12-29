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

#include "Harness/Scenario.h"
#include "Harness/Harness.h"
#include "data/dbc/DBCStores.h"
#include "data/world/ObjectMgr.h"
#include "entities/creature/Creature.h"
#include "entities/item/Item.h"
#include "entities/item/ReforgeRules.h"
#include "entities/player/Player.h"
#include "entities/player/inventory/InventoryMgr.h"
#include "session/OpcodeTable.h"
#include "session/WorldSession.h"
#include "Opcodes.h"
#include "WorldPacket.h"

#include <functional>
#include <string>
#include <vector>

// The reforger (orders 3800-3809). Every request is the client's packet through the opcode table, to a reforger npc.
namespace Harness
{
    namespace
    {
        const Pt RP = { -3122.6f, -261.3f, 46.0f };

        const uint32 kSpirit = ITEM_MOD_SPIRIT;
        const uint32 kHit = ITEM_MOD_HIT_RATING;
        const uint32 kCrit = ITEM_MOD_CRIT_RATING;
        const uint32 kHaste = ITEM_MOD_HASTE_RATING;
        const uint32 kMastery = ITEM_MOD_MASTERY_RATING;
        const uint32 kLastItemEntry = 83086;                // the last item of build 15595
        const uint64 kPurse = 100000000;                    // 10000 gold

        std::string Judge(char const* name, bool ok, std::string const& seen)
        {
            return std::string(name) + (ok ? "=OK(" : "=BUG(") + seen + ")";
        }

        std::string N(int64 v) { return std::to_string(v); }

        /// Every number of the character sheet a worn item or a reforge can move.
        struct Sheet
        {
            std::vector<int64> ratings;
            std::vector<float> stats;

            bool operator==(Sheet const& o) const { return ratings == o.ratings && stats == o.stats; }

            static Sheet Of(Player const& p)
            {
                Sheet s;
                for (uint32 cr = 0; cr < MAX_COMBAT_RATING; ++cr)
                {
                    s.ratings.push_back(p.GetUInt32Value(PLAYER_FIELD_COMBAT_RATING_1 + cr));
                }
                for (uint32 i = 0; i < MAX_STATS; ++i)
                {
                    s.stats.push_back(p.GetStat(Stats(i)));
                    s.stats.push_back(p.GetFloatValue(UNIT_FIELD_POSSTAT0 + i));
                    s.stats.push_back(p.GetFloatValue(UNIT_FIELD_NEGSTAT0 + i));
                }
                s.stats.push_back(float(p.GetArmor()));
                s.stats.push_back(float(p.GetMaxHealth()));
                return s;
            }
        };

        /// `after` is `before` with `removed` crit rating gone from the three crit ratings and `added` mastery.
        bool CritToMastery(Sheet const& before, Sheet const& after, int32 removed, int32 added)
        {
            Sheet expected = before;
            expected.ratings[CR_CRIT_MELEE] -= removed;
            expected.ratings[CR_CRIT_RANGED] -= removed;
            expected.ratings[CR_CRIT_SPELL] -= removed;
            expected.ratings[CR_MASTERY] += added;
            return expected == after;
        }

        ItemReforgeEntry const* Reforge(uint32 source, uint32 target)
        {
            for (uint32 id = 0; id < sItemReforgeStore.GetNumRows(); ++id)
            {
                ItemReforgeEntry const* entry = sItemReforgeStore.LookupEntry(id);
                if (entry && entry->Source_stat == source && entry->FinalStat == target)
                {
                    return entry;
                }
            }
            return nullptr;
        }

        int32 TemplateStat(ItemPrototype const& proto, uint32 stat)
        {
            for (uint32 i = 0; i < MAX_ITEM_PROTO_STATS; ++i)
            {
                if (proto.ItemStat[i].ItemStatType == stat)
                {
                    return proto.ItemStat[i].ItemStatValue;
                }
            }
            return 0;
        }

        class ReforgeScenario : public Scenario
        {
        public:
            ReforgeScenario(char const* name, int order) : Scenario(name, order) {}
            bool UsesPlayer() const override { return true; }

            void Prepare() override
            {
                m_player = SpawnPlayer(RP.x, RP.y, Ground(RP.x, RP.y, RP.z), 0.0f, CLASS_WARRIOR);
                StagePlan plan;
                plan.level = 85;
                if (!m_player || !StagePlayer(*m_player, plan))
                {
                    Verdict("reforge=INVALID(spawn or stage failed)");
                    return;
                }
                m_npc = Reforger();
                m_toMastery = Reforge(kCrit, kMastery);
                if (!m_npc || !m_toMastery)
                {
                    Verdict("reforge=INVALID(no reforger npc the player may use, or no crit to mastery reforge)");
                    return;
                }
                m_player->SetMoney(kPurse);
                SessionOf(*m_player)->SetSocketlessSink(&ReforgeScenario::Heard, this);
                std::string body = Run(*m_player);
                if (m_stuck)
                {
                    body = "moves=INVALID(" + std::to_string(m_stuck) + " did not happen) | " + body;
                }
                SessionOf(*m_player)->SetSocketlessSink(nullptr, nullptr);
                Verdict(body);
            }

        protected:
            virtual std::string Run(Player& p) = 0;

            /// A ring, neck or cloak of item level `low` to `high` with crit and haste but no hit or mastery, equipped.
            Item* Wear(Player& p, uint32 low = ReforgeRules::MIN_ITEM_LEVEL, uint32 high = 1000)
            {
                return Wear(p, [low, high](ItemPrototype const& proto)
                {
                    return proto.ItemLevel >= low && proto.ItemLevel <= high && !proto.RandomProperty &&
                           !proto.RandomSuffix && TemplateStat(proto, kCrit) > 0 && TemplateStat(proto, kHaste) > 0 &&
                           !TemplateStat(proto, kHit) && !TemplateStat(proto, kMastery) && !TemplateStat(proto, kSpirit);
                }, low < ReforgeRules::MIN_ITEM_LEVEL ? 28000 : 50000);
            }

            /// The first free place of the backpack, as a position.
            static uint16 Pack(Player& p)
            {
                uint8 slot = INVENTORY_SLOT_ITEM_START;
                while (slot < INVENTORY_SLOT_ITEM_END && p.GetInventoryMgr().GetItemByPos(INVENTORY_SLOT_BAG_0, slot))
                {
                    ++slot;
                }
                return (INVENTORY_SLOT_BAG_0 << 8) | slot;
            }

            /// The player's own move of the item; a move that does not happen is counted, and every verdict asks for none.
            void Move(Player& p, Item& item, uint16 to)
            {
                p.SwapItem(item.GetPos(), to);
                m_stuck += item.GetPos() != to;
            }

            Item* Wear(Player& p, std::function<bool(ItemPrototype const&)> const& fits, uint32 first = 50000)
            {
                for (uint32 entry = first; entry <= kLastItemEntry; ++entry)
                {
                    ItemPrototype const* proto = sObjectMgr.GetItemPrototype(entry);
                    if (!proto || (proto->InventoryType != INVTYPE_FINGER && proto->InventoryType != INVTYPE_NECK &&
                                   proto->InventoryType != INVTYPE_CLOAK) ||
                        proto->ItemSet || proto->ScalingStatDistribution || proto->RequiredSkill || proto->RequiredSpell ||
                        proto->RequiredHonorRank || proto->RequiredReputationFaction || proto->HolidayId || proto->Area ||
                        proto->Map || !proto->SellPrice || !fits(*proto))
                    {
                        continue;
                    }
                    uint16 dest = 0;
                    if (p.CanEquipNewItem(NULL_SLOT, dest, entry, false) == EQUIP_ERR_OK)
                    {
                        return p.EquipNewItem(dest, entry, true);
                    }
                }
                return nullptr;
            }

            /// CMSG_REFORGE_ITEM as the 4.3.4 client writes it; the answer's bit, or -1 when none came.
            int Ask(Player& p, uint32 reforgeId, uint32 bag, uint32 slot, ObjectGuid npc)
            {
                m_answer = -1;
                WorldPacket packet(CMSG_REFORGE_ITEM, 4 + 4 + 4 + 1 + 8);
                packet << uint32(reforgeId) << uint32(slot) << uint32(bag);
                packet.WriteGuidMask<2, 6, 3, 4, 1, 0, 7, 5>(npc);
                packet.WriteGuidBytes<2, 3, 6, 4, 1, 0, 7, 5>(npc);
                opcodeTable[CMSG_REFORGE_ITEM].handler(*SessionOf(p), packet);
                return m_answer;
            }

            int Ask(Player& p, uint32 reforgeId, Item const& item)
            {
                return Ask(p, reforgeId, item.GetBagSlot(), item.GetSlot(), m_npc->GetObjectGuid());
            }

            ReforgeRules::Amounts Expected(Item const& item) const
            {
                return ReforgeRules::Moved(TemplateStat(*item.GetProto(), kCrit), m_toMastery->Source_multiplier,
                                           m_toMastery->FinalMultiplier);
            }

            static uint32 Enchant(Item const& item) { return item.GetEnchantmentId(REFORGE_ENCHANTMENT_SLOT); }

            Creature* m_npc = nullptr;
            ItemReforgeEntry const* m_toMastery = nullptr;

        private:
            /// A reforger beside the player that he may use: each side has its own.
            Creature* Reforger()
            {
                for (uint32 entry : { 54441u, 54471u })
                {
                    Creature* c = Spawn(entry, RP.x + 2.0f, RP.y, Ground(RP.x + 2.0f, RP.y, RP.z), 3.14159f);
                    if (c)
                    {
                        Silence(c);
                        if (m_player->GetNPCIfCanInteractWith(c->GetObjectGuid(), UNIT_NPC_FLAG_REFORGER))
                        {
                            return c;
                        }
                    }
                }
                return nullptr;
            }

            static void Heard(void* context, WorldPacket const& packet)
            {
                if (packet.GetOpcode() == SMSG_REFORGE_RESULT)
                {
                    WorldPacket sent(packet);
                    sent.FlushBits();                       // as the session does before it sends
                    static_cast<ReforgeScenario*>(context)->m_answer = (sent.contents()[0] & 0x80) ? 1 : 0;
                }
            }

            Player* m_player = nullptr;
            int m_answer = -1;
            uint32 m_stuck = 0;
        };

        /// 3800: a worn item's crit reforged into mastery moves exactly the client's amounts and costs its price.
        class ReforgeWorn : public ReforgeScenario
        {
        public:
            ReforgeWorn() : ReforgeScenario("reforge-worn-item", 3800) {}

            std::string Run(Player& p) override
            {
                Item* item = Wear(p);
                if (!item)
                {
                    return "reforged=INVALID(no item)";
                }
                Sheet const before = Sheet::Of(p);
                uint64 const money = p.GetMoney();
                int const answer = Ask(p, m_toMastery->ID, *item);
                ReforgeRules::Amounts const a = Expected(*item);
                uint32 const price = ReforgeRules::Cost(item->GetProto()->SellPrice);
                bool const ok = answer == 1 && Enchant(*item) == m_toMastery->ID && a.added > 0 &&
                                CritToMastery(before, Sheet::Of(p), a.removed, a.added) && money - p.GetMoney() == price;
                return Judge("reforged", ok, "item " + N(item->GetEntry()) + ", answer " + N(answer) + ", crit -" +
                             N(a.removed) + " mastery +" + N(a.added) + ", paid " + N(money - p.GetMoney()) + " of " + N(price));
            }
        };

        /// 3801: a reforged item is refused until it is restored, and nothing changes.
        class ReforgeTwice : public ReforgeScenario
        {
        public:
            ReforgeTwice() : ReforgeScenario("reforge-second-refused", 3801) {}

            std::string Run(Player& p) override
            {
                Item* item = Wear(p);
                ItemReforgeEntry const* hasteToHit = Reforge(kHaste, kHit);
                if (!item || !hasteToHit || Ask(p, m_toMastery->ID, *item) != 1)
                {
                    return "second=INVALID(no item or first reforge refused)";
                }
                Sheet const once = Sheet::Of(p);
                uint64 const money = p.GetMoney();
                int const same = Ask(p, m_toMastery->ID, *item);
                int const other = Ask(p, hasteToHit->ID, *item);
                bool const ok = same == 0 && other == 0 && Sheet::Of(p) == once && p.GetMoney() == money &&
                                Enchant(*item) == m_toMastery->ID;
                return Judge("second", ok, "answers " + N(same) + " " + N(other) + ", money taken " + N(money - p.GetMoney()));
            }
        };

        /// 3802: restoring is free and gives the exact starting numbers, however often it is repeated.
        class ReforgeRestored : public ReforgeScenario
        {
        public:
            ReforgeRestored() : ReforgeScenario("reforge-restore", 3802) {}

            std::string Run(Player& p) override
            {
                Item* item = Wear(p);
                if (!item)
                {
                    return "restored=INVALID(no item)";
                }
                Sheet const before = Sheet::Of(p);
                bool ok = true;
                for (uint32 round = 0; round < 3; ++round)
                {
                    ok = ok && Ask(p, m_toMastery->ID, *item) == 1;
                    uint64 const money = p.GetMoney();
                    ok = ok && Ask(p, 0, *item) == 1 && p.GetMoney() == money && !Enchant(*item);
                    ok = ok && Ask(p, 0, *item) == 1;
                    ok = ok && Sheet::Of(p) == before;
                }
                return Judge("restored", ok, "item " + N(item->GetEntry()));
            }
        };

        /// 3803: the reforge goes off with the item and comes back with it, through the player's own moves.
        class ReforgeUnequipped : public ReforgeScenario
        {
        public:
            ReforgeUnequipped() : ReforgeScenario("reforge-unequip", 3803) {}

            std::string Run(Player& p) override
            {
                Item* item = Wear(p);
                if (!item)
                {
                    return "moved=INVALID(no item)";
                }
                uint16 const worn = item->GetPos();
                uint16 const pack = Pack(p);
                Sheet const reforged = [&] { Ask(p, m_toMastery->ID, *item); return Sheet::Of(p); }();
                Move(p, *item, pack);
                Sheet const bare = Sheet::Of(p);
                Move(p, *item, worn);
                bool const again = Sheet::Of(p) == reforged;
                // the same moves with the item restored give the numbers to compare with
                Ask(p, 0, *item);
                Sheet const plain = Sheet::Of(p);
                Move(p, *item, pack);
                Sheet const plainBare = Sheet::Of(p);
                return Judge("moved", again && bare == plainBare && !(reforged == plain),
                             "back on " + N(again) + ", nothing left behind " + N(bare == plainBare));
            }
        };

        /// 3804: the numbers a login builds are those of the reforge. The harness has no save and load of a character,
        /// so this takes every worn item off and puts it on again as the login does.
        class ReforgeReapplied : public ReforgeScenario
        {
        public:
            ReforgeReapplied() : ReforgeScenario("reforge-login-apply", 3804) {}

            std::string Run(Player& p) override
            {
                Item* item = Wear(p);
                if (!item)
                {
                    return "login=INVALID(no item)";
                }
                Sheet const plain = Sheet::Of(p);
                p._RemoveAllItemMods();
                Sheet const bare = Sheet::Of(p);
                p._ApplyAllItemMods();
                Ask(p, m_toMastery->ID, *item);
                Sheet const reforged = Sheet::Of(p);
                p._RemoveAllItemMods();
                bool const off = Sheet::Of(p) == bare;
                p._ApplyAllItemMods();
                bool const kept = Sheet::Of(p) == reforged;
                Ask(p, 0, *item);
                bool const restored = Sheet::Of(p) == plain;
                return Judge("login", off && kept && restored, "off " + N(off) + ", kept " + N(kept) + ", restored " + N(restored));
            }
        };

        /// 3805: a broken item gives nothing, reforged or not, and repairing it gives the reforge back once.
        class ReforgeBroken : public ReforgeScenario
        {
        public:
            ReforgeBroken() : ReforgeScenario("reforge-broken-item", 3805) {}

            std::string Run(Player& p) override
            {
                // a ring has no durability: a cloak or neck without one cannot break either, so the item is given one
                Item* item = Wear(p);
                if (!item)
                {
                    return "broken=INVALID(no item)";
                }
                item->SetUInt32Value(ITEM_FIELD_MAXDURABILITY, 100);
                item->SetUInt32Value(ITEM_FIELD_DURABILITY, 100);
                Sheet const plain = Sheet::Of(p);
                p.DurabilityPointsLoss(item, 100);
                Sheet const broken = Sheet::Of(p);
                p.DurabilityPointsLoss(item, -100);
                Ask(p, m_toMastery->ID, *item);
                Sheet const reforged = Sheet::Of(p);
                p.DurabilityPointsLoss(item, 100);
                bool const off = Sheet::Of(p) == broken;
                bool const restoredBroken = Ask(p, 0, *item) == 1 && Sheet::Of(p) == broken;
                bool const reforgedBroken = Ask(p, m_toMastery->ID, *item) == 1 && Sheet::Of(p) == broken;
                p.DurabilityPointsLoss(item, -100);
                bool const on = Sheet::Of(p) == reforged;
                Ask(p, 0, *item);
                bool const clean = Sheet::Of(p) == plain;
                return Judge("broken", off && restoredBroken && reforgedBroken && on && clean,
                             "off " + N(off) + ", restored " + N(restoredBroken) + ", reforged " + N(reforgedBroken) +
                             ", repaired " + N(on) + ", clean " + N(clean));
            }
        };

        /// 3806: an item reforged in the backpack changes nothing until it is worn.
        class ReforgeCarried : public ReforgeScenario
        {
        public:
            ReforgeCarried() : ReforgeScenario("reforge-carried-item", 3806) {}

            std::string Run(Player& p) override
            {
                Item* item = Wear(p);
                if (!item)
                {
                    return "carried=INVALID(no item)";
                }
                uint16 const worn = item->GetPos();
                uint16 const pack = Pack(p);
                Sheet const plain = Sheet::Of(p);
                Move(p, *item, pack);
                Sheet const bare = Sheet::Of(p);
                bool const taken = Ask(p, m_toMastery->ID, *item) == 1 && Sheet::Of(p) == bare;
                Move(p, *item, worn);
                ReforgeRules::Amounts const a = Expected(*item);
                bool const on = CritToMastery(plain, Sheet::Of(p), a.removed, a.added);
                return Judge("carried", taken && on, "unworn unchanged " + N(taken) + ", worn " + N(on));
            }
        };

        /// 3807: the crit of a random suffix is reforged like a template's.
        class ReforgeSuffix : public ReforgeScenario
        {
        public:
            ReforgeSuffix() : ReforgeScenario("reforge-random-suffix", 3807) {}

            std::string Run(Player& p) override
            {
                // the crit is the suffix's first, and then its fourth enchantment
                return Try(p, "first", 0) + " | " + Try(p, "fourth", 3) + " | " + MainHand(p);
            }

        private:
            std::string Try(Player& p, char const* name, uint32 place)
            {
                ItemRandomSuffixEntry const* suffix = CritSuffix(place);
                Item* item = Wear(p, [](ItemPrototype const& proto)
                {
                    return proto.ItemLevel >= ReforgeRules::MIN_ITEM_LEVEL && proto.RandomSuffix &&
                           !TemplateStat(proto, kCrit) && !TemplateStat(proto, kMastery);
                });
                if (!item || !suffix)
                {
                    return std::string(name) + "=INVALID(no item or suffix)";
                }
                uint16 const worn = item->GetPos();
                uint16 const pack = Pack(p);
                Move(p, *item, pack);
                item->SetItemRandomProperties(-int32(suffix->ID));
                Sheet const bare = Sheet::Of(p);
                Move(p, *item, worn);
                Sheet const plain = Sheet::Of(p);
                int32 const crit = int32(suffix->AllocationPct[place] * item->GetItemSuffixFactor() / 10000);
                bool const given = crit > 0 && plain.ratings[CR_CRIT_MELEE] - bare.ratings[CR_CRIT_MELEE] == crit;
                ReforgeRules::Amounts const a = ReforgeRules::Moved(crit, m_toMastery->Source_multiplier,
                                                                    m_toMastery->FinalMultiplier);
                bool const moved = Ask(p, m_toMastery->ID, *item) == 1 && CritToMastery(plain, Sheet::Of(p), a.removed, a.added);
                bool const back = Ask(p, 0, *item) == 1 && Sheet::Of(p) == plain;
                std::string const seen = "item " + N(item->GetEntry()) + " suffix " + N(suffix->ID) + ", crit " + N(crit) +
                                         ", given " + N(given) + ", moved " + N(moved) + ", back " + N(back);
                p.DestroyItem(item->GetBagSlot(), item->GetSlot(), true);
                return Judge(name, given && moved && back, seen);
            }

            /// A weapon keeps every enchantment of its suffix, and its reforge, when it leaves the main hand.
            std::string MainHand(Player& p)
            {
                ItemRandomSuffixEntry const* suffix = CritSuffix(3);
                p.DestroyItem(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_MAINHAND, true);
                uint16 dest = 0;
                Item* item = nullptr;
                for (uint32 entry = 50000; suffix && !item && entry <= kLastItemEntry; ++entry)
                {
                    ItemPrototype const* proto = sObjectMgr.GetItemPrototype(entry);
                    if (proto && proto->Class == ITEM_CLASS_WEAPON && proto->RandomSuffix &&
                        proto->ItemLevel >= ReforgeRules::MIN_ITEM_LEVEL && !TemplateStat(*proto, kCrit) &&
                        !TemplateStat(*proto, kMastery) &&
                        p.CanEquipNewItem(EQUIPMENT_SLOT_MAINHAND, dest, entry, false) == EQUIP_ERR_OK)
                    {
                        item = p.EquipNewItem(dest, entry, true);
                    }
                }
                if (!item)
                {
                    return "mainhand=INVALID(no weapon or suffix)";
                }
                uint16 const worn = item->GetPos();
                uint16 const pack = Pack(p);
                Move(p, *item, pack);
                item->SetItemRandomProperties(-int32(suffix->ID));
                Move(p, *item, worn);
                Sheet const plain = Sheet::Of(p);
                bool const asked = Ask(p, m_toMastery->ID, *item) == 1;
                Sheet const reforged = Sheet::Of(p);
                Move(p, *item, pack);
                bool const whole = item->GetEnchantmentId(PROP_ENCHANTMENT_SLOT_3) == suffix->Enchantment[3];
                Move(p, *item, worn);
                bool const again = Sheet::Of(p) == reforged && !(reforged == plain);
                return Judge("mainhand", worn == ((INVENTORY_SLOT_BAG_0 << 8) | EQUIPMENT_SLOT_MAINHAND) && asked && whole && again,
                             "item " + N(item->GetEntry()) + ", whole " + N(whole) + ", back on " + N(again));
            }

            /// A suffix that gives crit through its enchantment `place` alone, and no mastery.
            static ItemRandomSuffixEntry const* CritSuffix(uint32 place)
            {
                for (uint32 id = 0; id < sItemRandomSuffixStore.GetNumRows(); ++id)
                {
                    ItemRandomSuffixEntry const* suffix = sItemRandomSuffixStore.LookupEntry(id);
                    bool fits = suffix != nullptr;
                    for (uint32 k = 0; fits && k < 5; ++k)
                    {
                        SpellItemEnchantmentEntry const* enchant = sSpellItemEnchantmentStore.LookupEntry(suffix->Enchantment[k]);
                        bool const crit = enchant && enchant->Effect[0] == ITEM_ENCHANTMENT_TYPE_STAT &&
                                          enchant->EffectArg[0] == kCrit && suffix->AllocationPct[k];
                        bool const mastery = enchant && enchant->Effect[0] == ITEM_ENCHANTMENT_TYPE_STAT &&
                                             enchant->EffectArg[0] == kMastery;
                        fits = crit == (k == place) && !mastery;
                    }
                    if (fits)
                    {
                        return suffix;
                    }
                }
                return nullptr;
            }
        };

        /// 3808: refused without a change: a low item, a stat the item lacks or already has, too little money.
        class ReforgeRefused : public ReforgeScenario
        {
        public:
            ReforgeRefused() : ReforgeScenario("reforge-refusals", 3808) {}

            std::string Run(Player& p) override
            {
                ItemReforgeEntry const* noSource = Reforge(kMastery, kHit);
                ItemReforgeEntry const* hasTarget = Reforge(kCrit, kHaste);
                Item* low = Wear(p, 150, ReforgeRules::MIN_ITEM_LEVEL - 1);
                if (!low || !noSource || !hasTarget)
                {
                    return "low=INVALID(no item or reforge)";
                }
                std::string const lowRow = Refused(p, "low", m_toMastery->ID, *low);
                p.DestroyItem(low->GetBagSlot(), low->GetSlot(), true);
                Item* item = Wear(p);
                if (!item)
                {
                    return lowRow + " | source=INVALID(no item)";
                }
                std::string rows = lowRow + " | " + Refused(p, "source", noSource->ID, *item) + " | " +
                                   Refused(p, "target", hasTarget->ID, *item) + " | " + Refused(p, "unknown", 999999, *item);
                uint64 const price = ReforgeRules::Cost(item->GetProto()->SellPrice);
                p.SetMoney(price - 1);
                rows += " | " + Refused(p, "money", m_toMastery->ID, *item);
                p.SetMoney(price);
                bool const exact = Ask(p, m_toMastery->ID, *item) == 1 && p.GetMoney() == 0;
                return rows + " | " + Judge("exactMoney", exact, "price " + N(price));
            }

        private:
            std::string Refused(Player& p, char const* name, uint32 reforgeId, Item const& item)
            {
                Sheet const before = Sheet::Of(p);
                uint64 const money = p.GetMoney();
                int const answer = Ask(p, reforgeId, item);
                return Judge(name, answer == 0 && !Enchant(item) && p.GetMoney() == money && Sheet::Of(p) == before,
                             "answer " + N(answer));
            }
        };

        /// 3809: requests no client window makes: another npc, no item there, a bank slot, numbers out of range.
        class ReforgeCheats : public ReforgeScenario
        {
        public:
            ReforgeCheats() : ReforgeScenario("reforge-cheats", 3809) {}

            std::string Run(Player& p) override
            {
                Item* item = Wear(p);
                Creature* camel = Spawn(2958, RP.x, RP.y + 2.0f, Ground(RP.x, RP.y + 2.0f, RP.z), 0.0f);
                if (!item || !camel)
                {
                    return "npc=INVALID(no item or npc)";
                }
                Silence(camel);
                uint32 const bag = item->GetBagSlot();
                uint32 const slot = item->GetSlot();
                ObjectGuid const npc = m_npc->GetObjectGuid();
                Sheet const before = Sheet::Of(p);
                uint64 const money = p.GetMoney();
                int const wrongNpc = Ask(p, m_toMastery->ID, bag, slot, camel->GetObjectGuid());
                int const noNpc = Ask(p, m_toMastery->ID, bag, slot, ObjectGuid());
                int const empty = Ask(p, m_toMastery->ID, INVENTORY_SLOT_BAG_0, uint8(Pack(p)), npc);
                int const wrapped = Ask(p, m_toMastery->ID, bag + 256, slot + 256, npc);
                int const noBag = Ask(p, m_toMastery->ID, INVENTORY_SLOT_BAG_START, 0, npc);
                bool const unchanged = !Enchant(*item) && p.GetMoney() == money && Sheet::Of(p) == before;
                uint16 const bank = (INVENTORY_SLOT_BAG_0 << 8) | BANK_SLOT_ITEM_START;
                p.SwapItem(item->GetPos(), bank);
                int const banked = Ask(p, m_toMastery->ID, INVENTORY_SLOT_BAG_0, BANK_SLOT_ITEM_START, npc);
                bool const ok = wrongNpc == 0 && noNpc == 0 && empty == 0 && wrapped == 0 && noBag == 0 && banked == 0 &&
                                unchanged && item->GetPos() == bank && !Enchant(*item) && p.GetMoney() == money;
                return Judge("npc", ok, "answers " + N(wrongNpc) + " " + N(noNpc) + " " + N(empty) + " " + N(wrapped) +
                             " " + N(noBag) + " " + N(banked) + ", unchanged " + N(unchanged));
            }
        };
    }

    void RegisterReforgeScenarios(Runner& r)
    {
        r.Register(new ReforgeWorn());
        r.Register(new ReforgeTwice());
        r.Register(new ReforgeRestored());
        r.Register(new ReforgeUnequipped());
        r.Register(new ReforgeReapplied());
        r.Register(new ReforgeBroken());
        r.Register(new ReforgeCarried());
        r.Register(new ReforgeSuffix());
        r.Register(new ReforgeRefused());
        r.Register(new ReforgeCheats());
    }
}
