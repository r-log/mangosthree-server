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
 * @file ScenariosProfessionCraft.cpp
 * @brief What a craft asks for before it takes anything: its tool and a free slot, and what a profession's gem or
 * enchantment asks of its wearer (4440 to 4451). Casts, gems and trades are the client's packets.
 */

#include "Harness/Scenario.h"
#include "Harness/Harness.h"
#include "entities/item/Item.h"
#include "entities/player/Player.h"
#include "entities/player/PlayerRegistry.h"
#include "entities/player/interaction/TradeData.h"
#include "entities/player/inventory/InventoryMgr.h"
#include "session/OpcodeTable.h"
#include "session/WorldSession.h"
#include "session/handlers/spells/SpellHandlers.h"
#include "session/packets/spells/CastTargetsPacket.h"
#include "spells/pipeline/Spell.h"
#include "Opcodes.h"
#include "WorldPacket.h"

#include <string>
#include <vector>

namespace Harness
{
    namespace
    {
        const Pt CP = { -3122.6f, -261.3f, 46.0f };

        const uint32 kEnchantChest = 7420;                  // Minor Health: rod category, Strange Dust x1
        const uint32 kAbyssalShatter = 69412;               // rod category, Abyss Crystal x1, random shards
        const uint32 kJasperRing = 73494;                   // Jeweler's Setting x1 and Jasper x1, one ring
        const uint32 kFiller = 2853;                        // Copper Bracers: one to a slot
        const uint32 kDust = 10940;
        const uint32 kCopperRod = 6218;
        const uint32 kSilverRod = 6339;
        const uint32 kChest = 3471;                         // Copper Chain Vest
        const uint32 kVellum = 38682;
        const uint32 kScroll = 38766;                       // what a vellum becomes under kEnchantChest
        const uint32 kChestHealth = 41;                     // the enchantment of kEnchantChest

        std::string Num(int64 v) { return std::to_string(v); }

        std::string Judge(char const* name, bool ok, std::string const& seen)
        {
            return std::string(name) + (ok ? "=OK(" : "=BUG(") + seen + ")";
        }

        class CraftScenario : public Scenario
        {
        public:
            CraftScenario(char const* name, int order) : Scenario(name, order) {}
            bool UsesPlayer() const override { return true; }

        protected:
            /// A level 85 player `off` yards along x, its cast failures heard.
            Player* Stand(float off = 0.0f)
            {
                Player* p = SpawnPlayer(CP.x + off, CP.y, Ground(CP.x + off, CP.y, CP.z), 0.0f);
                if (!p)
                {
                    return NULL;
                }
                StagePlan plan;
                plan.level = 85;
                if (!StagePlayer(*p, plan))
                {
                    return NULL;
                }
                SessionOf(*p)->SetSocketlessSink(&CraftScenario::Heard, this);
                return p;
            }

            void Done(Player* p, std::string const& body)
            {
                if (p)
                {
                    SessionOf(*p)->SetSocketlessSink(NULL, NULL);
                }
                Verdict(body);
            }

            static Item* Give(Player& p, uint32 entry, uint32 count = 1)
            {
                ItemPosCountVec dest;
                if (p.CanStoreNewItem(NULL_BAG, NULL_SLOT, dest, entry, count) != EQUIP_ERR_OK)
                {
                    return NULL;
                }
                return p.StoreNewItem(dest, entry, true);
            }

            static uint32 Held(Player& p, uint32 entry) { return p.GetInventoryMgr().GetItemCount(entry); }

            static void FillBags(Player& p)
            {
                while (Give(p, kFiller))
                {
                }
            }

            static bool Equip(Player& p, Item* item, uint8 slot)
            {
                if (!item)
                {
                    return false;
                }
                ObjectGuid const guid = item->GetObjectGuid();
                p.SwapItem(item->GetPos(), uint16((INVENTORY_SLOT_BAG_0 << 8) | slot));
                Item* worn = p.GetInventoryMgr().GetItemByPos(INVENTORY_SLOT_BAG_0, slot);
                return worn && worn->GetObjectGuid() == guid;
            }

            static void Unequip(Player& p, uint8 slot)
            {
                Item* worn = p.GetInventoryMgr().GetItemByPos(INVENTORY_SLOT_BAG_0, slot);
                ItemPosCountVec dest;
                if (worn && p.CanStoreItem(NULL_BAG, NULL_SLOT, dest, worn, false) == EQUIP_ERR_OK)
                {
                    p.RemoveItem(INVENTORY_SLOT_BAG_0, slot, true);
                    p.StoreItem(dest, worn, true);
                }
            }

            /// The client's CMSG_CAST_SPELL; `item` its item target, or the caster himself without one. `trade` names
            /// the trade window's slot for what is not traded.
            void Cast(Player& p, uint32 spell, Item* item = NULL, bool trade = false)
            {
                m_failure = 0;
                WorldPacket packet(CMSG_CAST_SPELL, 64);
                packet << uint8(1) << uint32(spell) << uint32(0) << uint8(0);
                if (trade)
                {
                    packet << uint32(TARGET_FLAG_TRADE_ITEM);
                    packet << ObjectGuid(uint64(TRADE_SLOT_NONTRADED)).WriteAsPacked();
                }
                else
                {
                    SpellCastTargets targets;
                    if (item)
                    {
                        targets.setItemTarget(item);
                    }
                    else
                    {
                        targets.setUnitTarget(&p);
                    }
                    WriteCastTargets(packet, targets);
                }
                SpellHandlers::HandleCastSpell(*SessionOf(p), packet);
            }

            uint32 m_failure = 0;                           ///< the last SMSG_CAST_FAILED result

        private:
            static void Heard(void* context, WorldPacket const& packet)
            {
                if (packet.GetOpcode() != SMSG_CAST_FAILED)
                {
                    return;
                }
                WorldPacket copy(packet);
                uint8 castCount = 0, result = 0;
                uint32 spell = 0;
                copy >> castCount >> spell >> result;
                static_cast<CraftScenario*>(context)->m_failure = result;
            }
        };

        /// 4440: an enchantment needs a runed rod. Without one the cast is refused with the tool failure and keeps the
        /// reagents; with a rod of a higher rank than it names it is made. A triggered cast needs no rod.
        class ToolNeeded : public CraftScenario
        {
        public:
            ToolNeeded() : CraftScenario("craft-tool-needed", 4440) {}

            void Prepare() override
            {
                Player* p = Stand();
                Item* chest = p ? Give(*p, kChest) : NULL;
                if (!chest || !Give(*p, kDust, 3))
                {
                    Done(p, "refused=INVALID(spawn or store failed)");
                    return;
                }
                p->learnSpell(kEnchantChest, false);
                p->SetSkill(SKILL_ENCHANTING, 100, 150);
                m_player = p->GetObjectGuid();
                m_chest = chest->GetObjectGuid();
                Cast(*p, kEnchantChest, chest);
                At(12000, [this]()
                {
                    Player* p = sPlayerRegistry.Find(m_player);
                    Item* chest = p ? p->GetInventoryMgr().GetItemByGuid(m_chest) : NULL;
                    if (!chest)
                    {
                        Done(p, "refused=INVALID(the player or item was gone)");
                        return;
                    }
                    m_refused = Judge("refused", !chest->GetEnchantmentId(PERM_ENCHANTMENT_SLOT) && Held(*p, kDust) == 3 &&
                                      m_failure == SPELL_FAILED_TOTEM_CATEGORY,
                                      "enchantment " + Num(chest->GetEnchantmentId(PERM_ENCHANTMENT_SLOT)) + ", dust " +
                                      Num(Held(*p, kDust)) + ", answer " + Num(m_failure));
                    Give(*p, kSilverRod);
                    Cast(*p, kEnchantChest, chest);
                });
                At(24000, [this]()
                {
                    Player* p = sPlayerRegistry.Find(m_player);
                    Item* chest = p ? p->GetInventoryMgr().GetItemByGuid(m_chest) : NULL;
                    if (!chest)
                    {
                        Done(p, "better=INVALID(the player or item was gone)");
                        return;
                    }
                    m_better = Judge("better", chest->GetEnchantmentId(PERM_ENCHANTMENT_SLOT) == kChestHealth &&
                                     Held(*p, kDust) == 2,
                                     "enchantment " + Num(chest->GetEnchantmentId(PERM_ENCHANTMENT_SLOT)) +
                                     ", dust " + Num(Held(*p, kDust)) + ", answer " + Num(m_failure));
                    p->DestroyItemCount(kSilverRod, 1, true);
                    chest->ClearEnchantment(PERM_ENCHANTMENT_SLOT);
                    p->CastSpell(p, kAbyssalShatter, true);
                });
                At(29000, [this]()                          // the shatter takes three seconds, triggered or not
                {
                    Player* p = sPlayerRegistry.Find(m_player);
                    const uint32 shattered = p ? Held(*p, 34054) + Held(*p, 34055) : 0;
                    Done(p, m_refused + " | " + m_better + " | " +
                            Judge("triggered", shattered > 0, "materials " + Num(shattered)));
                });
            }

        private:
            ObjectGuid m_player, m_chest;
            std::string m_refused, m_better;
        };

        /// 4441: Abyssal Shatter rolls shards from its loot: with no free slot it is refused and keeps its crystal;
        /// with one slot free the crystal becomes shards.
        class LootCraftNeedsRoom : public CraftScenario
        {
        public:
            LootCraftNeedsRoom() : CraftScenario("craft-loot-full-bags", 4441) {}

            void Prepare() override
            {
                Player* p = Stand();
                if (!p || !Give(*p, 22463) || !Give(*p, 34057, 2))
                {
                    Done(p, "refused=INVALID(spawn or store failed)");
                    return;
                }
                FillBags(*p);
                p->learnSpell(kAbyssalShatter, false);
                p->SetSkill(SKILL_ENCHANTING, 525, 525);
                m_player = p->GetObjectGuid();
                Cast(*p, kAbyssalShatter);
                At(12000, [this]()
                {
                    Player* p = sPlayerRegistry.Find(m_player);
                    if (!p)
                    {
                        Done(NULL, "refused=INVALID(the player was gone)");
                        return;
                    }
                    m_refused = Judge("refused", Held(*p, 34057) == 2, "crystals " + Num(Held(*p, 34057)) + ", answer " +
                                      Num(m_failure));
                    p->DestroyItemCount(kFiller, 1, true);
                    Cast(*p, kAbyssalShatter);
                });
                At(24000, [this]()
                {
                    Player* p = sPlayerRegistry.Find(m_player);
                    if (!p)
                    {
                        Done(NULL, "made=INVALID(the player was gone)");
                        return;
                    }
                    const uint32 shards = Held(*p, 34054) + Held(*p, 34055);
                    Done(p, m_refused + " | " + Judge("made", Held(*p, 34057) == 1 && shards > 0,
                                                      "crystals " + Num(Held(*p, 34057)) + ", materials " + Num(shards)));
                });
            }

        private:
            ObjectGuid m_player;
            std::string m_refused;
        };

        /// 4442: a craft that names its item (effect 157) is refused with full bags and keeps its reagents.
        class ItemCraftNeedsRoom : public CraftScenario
        {
        public:
            ItemCraftNeedsRoom() : CraftScenario("craft-item-full-bags", 4442) {}

            void Prepare() override
            {
                Player* p = Stand();
                if (!p || !Give(*p, 52188, 2) || !Give(*p, 52182, 2))
                {
                    Done(p, "refused=INVALID(spawn or store failed)");
                    return;
                }
                FillBags(*p);
                p->learnSpell(kJasperRing, false);
                p->SetSkill(SKILL_JEWELCRAFTING, 525, 525);
                m_player = p->GetObjectGuid();
                Cast(*p, kJasperRing);
                At(12000, [this]()
                {
                    Player* p = sPlayerRegistry.Find(m_player);
                    if (!p)
                    {
                        Done(NULL, "refused=INVALID(the player was gone)");
                        return;
                    }
                    Done(p, Judge("refused", Held(*p, 52188) == 2 && Held(*p, 52182) == 2 && !Held(*p, 52306),
                                  "settings " + Num(Held(*p, 52188)) + ", jasper " + Num(Held(*p, 52182)) + ", rings " +
                                  Num(Held(*p, 52306))));
                });
            }

        private:
            ObjectGuid m_player;
        };

        /// 4443: an enchantment cast on a vellum makes its scroll and uses the vellum and the reagent.
        class VellumEnchant : public CraftScenario
        {
        public:
            VellumEnchant() : CraftScenario("craft-vellum-enchant", 4443) {}

            void Prepare() override
            {
                Player* p = Stand();
                Item* vellum = p ? Give(*p, kVellum) : NULL;
                if (!vellum || !Give(*p, kDust, 3) || !Give(*p, kCopperRod))
                {
                    Done(p, "scroll=INVALID(spawn or store failed)");
                    return;
                }
                p->learnSpell(kEnchantChest, false);
                p->SetSkill(SKILL_ENCHANTING, 100, 150);
                m_player = p->GetObjectGuid();
                Cast(*p, kEnchantChest, vellum);
                At(12000, [this]()
                {
                    Player* p = sPlayerRegistry.Find(m_player);
                    if (!p)
                    {
                        Done(NULL, "scroll=INVALID(the player was gone)");
                        return;
                    }
                    Done(p, Judge("scroll", Held(*p, kScroll) == 1 && !Held(*p, kVellum) && Held(*p, kDust) == 2,
                                  "scrolls " + Num(Held(*p, kScroll)) + ", vellum " + Num(Held(*p, kVellum)) + ", dust " +
                                  Num(Held(*p, kDust)) + ", answer " + Num(m_failure)));
                });
            }

        private:
            ObjectGuid m_player;
        };

        /// 4444: an enchanter enchants his partner's chest in the trade window; the enchantment lands as both accept.
        class TradeWindowEnchant : public CraftScenario
        {
        public:
            TradeWindowEnchant() : CraftScenario("craft-trade-window-enchant", 4444) {}

            void Prepare() override
            {
                Player* p = Stand();
                Player* other = p ? Stand(2.0f) : NULL;
                Item* chest = other ? Give(*other, kChest) : NULL;
                if (!chest || !Give(*p, kDust, 3) || !Give(*p, kCopperRod))
                {
                    Done(p, "traded=INVALID(spawn or store failed)");
                    return;
                }
                p->learnSpell(kEnchantChest, false);
                p->SetSkill(SKILL_ENCHANTING, 100, 150);

                ObjectGuid const guid = other->GetObjectGuid();
                WorldPacket open(CMSG_INITIATE_TRADE, 9);
                open.WriteGuidMask<0, 3, 5, 1, 4, 6, 7, 2>(guid);
                open.WriteGuidBytes<7, 4, 3, 5, 1, 2, 6, 0>(guid);
                opcodeTable[CMSG_INITIATE_TRADE].handler(*SessionOf(*p), open);
                WorldPacket put(CMSG_SET_TRADE_ITEM, 3);
                put << uint8(chest->GetSlot()) << uint8(TRADE_SLOT_NONTRADED) << uint8(chest->GetBagSlot());
                opcodeTable[CMSG_SET_TRADE_ITEM].handler(*SessionOf(*other), put);
                if (!p->GetTradeData() || !other->GetTradeData() || !other->GetTradeData()->GetItem(TRADE_SLOT_NONTRADED))
                {
                    Done(p, "traded=INVALID(the trade did not open)");
                    return;
                }

                Cast(*p, kEnchantChest, NULL, true);
                for (Player* accepting : { other, p })
                {
                    WorldPacket accept(CMSG_ACCEPT_TRADE, 4);
                    accept << uint32(7);
                    opcodeTable[CMSG_ACCEPT_TRADE].handler(*SessionOf(*accepting), accept);
                }
                SessionOf(*other)->SetSocketlessSink(NULL, NULL);
                Done(p, Judge("traded", chest->GetEnchantmentId(PERM_ENCHANTMENT_SLOT) == kChestHealth &&
                              Held(*p, kDust) == 2, "enchantment " + Num(chest->GetEnchantmentId(PERM_ENCHANTMENT_SLOT)) +
                              ", dust " + Num(Held(*p, kDust)) + ", answer " + Num(m_failure)));
            }
        };

        /// What the gem scenarios share: Spellfire Gloves (a yellow and a blue socket, bonus 2895) and the packet that
        /// sets gems in an item.
        class GemScenario : public CraftScenario
        {
        public:
            GemScenario(char const* name, int order) : CraftScenario(name, order) {}

        protected:
            static void Socket(Player& p, Item const* item, Item const* first, Item const* second)
            {
                WorldPacket packet(CMSG_SOCKET_GEMS, 32);
                packet << item->GetObjectGuid();
                packet << (first ? first->GetObjectGuid() : ObjectGuid());
                packet << (second ? second->GetObjectGuid() : ObjectGuid());
                packet << ObjectGuid();
                opcodeTable[CMSG_SOCKET_GEMS].handler(*SessionOf(p), packet);
            }
        };

        /// 4445: a yellow and a blue gem set in their sockets, and the socket bonus with them.
        class SocketWithBonus : public GemScenario
        {
        public:
            SocketWithBonus() : GemScenario("craft-socket-bonus", 4445) {}

            void Prepare() override
            {
                Player* p = Stand();
                Item* gloves = p ? Give(*p, 21847) : NULL;
                Item* yellow = p ? Give(*p, 52219) : NULL;
                Item* blue = p ? Give(*p, 52235) : NULL;
                if (!gloves || !yellow || !blue)
                {
                    Done(p, "set=INVALID(spawn or store failed)");
                    return;
                }
                Socket(*p, gloves, yellow, blue);
                const uint32 one = gloves->GetEnchantmentId(SOCK_ENCHANTMENT_SLOT);
                const uint32 two = gloves->GetEnchantmentId(SOCK_ENCHANTMENT_SLOT_2);
                const uint32 bonus = gloves->GetEnchantmentId(BONUS_ENCHANTMENT_SLOT);
                Done(p, Judge("set", one == 3999 && two == 4004 && bonus == 2895 && !Held(*p, 52219) && !Held(*p, 52235),
                              "gems " + Num(one) + "," + Num(two) + ", bonus " + Num(bonus)));
            }
        };

        /// 4446: a jeweler's own gem (Jewelcrafting 350) is set only by one with the skill; anyone else keeps the gem.
        class ProfessionGem : public GemScenario
        {
        public:
            ProfessionGem() : GemScenario("craft-profession-gem", 4446) {}

            void Prepare() override
            {
                Player* p = Stand();
                Item* gloves = p ? Give(*p, 21847) : NULL;
                Item* eye = p ? Give(*p, 42142) : NULL;
                if (!gloves || !eye)
                {
                    Done(p, "refused=INVALID(spawn or store failed)");
                    return;
                }
                Socket(*p, gloves, eye, NULL);
                const bool refused = !gloves->GetEnchantmentId(SOCK_ENCHANTMENT_SLOT) && Held(*p, 42142) == 1;
                const std::string seen = "enchantment " + Num(gloves->GetEnchantmentId(SOCK_ENCHANTMENT_SLOT)) +
                                         ", gems held " + Num(Held(*p, 42142));
                p->SetSkill(SKILL_JEWELCRAFTING, 350, 450);
                if (Item* held = p->GetInventoryMgr().GetItemByEntry(42142))
                {
                    Socket(*p, gloves, held, NULL);
                }
                const uint32 set = gloves->GetEnchantmentId(SOCK_ENCHANTMENT_SLOT);
                Done(p, Judge("refused", refused, seen) + " | " +
                        Judge("jeweler", set == 3732 && !Held(*p, 42142), "enchantment " + Num(set)));
            }
        };

        /// 4447: the enchanter's ring enchantment (4079, +40 agility, Enchanting 475) does nothing below the rank and
        /// is taken off cleanly with the ring.
        class EnchantmentNeedsSkill : public CraftScenario
        {
        public:
            EnchantmentNeedsSkill() : CraftScenario("craft-profession-enchant", 4447) {}

            void Prepare() override
            {
                Player* p = Stand();
                if (!p)
                {
                    Done(NULL, "below=INVALID(spawn failed)");
                    return;
                }
                const float bare = p->GetStat(STAT_AGILITY);
                Item* ring = Give(*p, 37151);
                if (!Equip(*p, ring, EQUIPMENT_SLOT_FINGER1))
                {
                    Done(p, "below=INVALID(the ring was not worn)");
                    return;
                }
                const float plain = p->GetStat(STAT_AGILITY);
                Unequip(*p, EQUIPMENT_SLOT_FINGER1);
                ring->SetEnchantment(PERM_ENCHANTMENT_SLOT, 4079, 0, 0);

                p->SetSkill(SKILL_ENCHANTING, 474, 525);
                Equip(*p, ring, EQUIPMENT_SLOT_FINGER1);
                const float below = p->GetStat(STAT_AGILITY);
                Unequip(*p, EQUIPMENT_SLOT_FINGER1);
                const float belowOff = p->GetStat(STAT_AGILITY);

                p->SetSkill(SKILL_ENCHANTING, 475, 525);
                Equip(*p, ring, EQUIPMENT_SLOT_FINGER1);
                const float at = p->GetStat(STAT_AGILITY);
                Unequip(*p, EQUIPMENT_SLOT_FINGER1);
                const float atOff = p->GetStat(STAT_AGILITY);

                Done(p, Judge("below", below == plain && belowOff == bare, "plain " + Num(int64(plain)) + ", worn " +
                              Num(int64(below)) + ", off " + Num(int64(belowOff))) + " | " +
                        Judge("at", at == plain + 40.0f && atOff == bare, "worn " + Num(int64(at)) + ", off " +
                              Num(int64(atOff))));
            }
        };

        /// 4448: a worn ring's enchantment stops as its wearer drops the profession and starts again with it.
        class EnchantmentFollowsSkill : public CraftScenario
        {
        public:
            EnchantmentFollowsSkill() : CraftScenario("craft-profession-enchant-dropped", 4448) {}

            void Prepare() override
            {
                Player* p = Stand();
                Item* ring = p ? Give(*p, 37151) : NULL;
                if (!ring)
                {
                    Done(p, "dropped=INVALID(spawn or store failed)");
                    return;
                }
                const float bare = p->GetStat(STAT_AGILITY);
                ring->SetEnchantment(PERM_ENCHANTMENT_SLOT, 4079, 0, 0);
                p->SetSkill(SKILL_ENCHANTING, 525, 525);
                if (!Equip(*p, ring, EQUIPMENT_SLOT_FINGER1))
                {
                    Done(p, "dropped=INVALID(the ring was not worn)");
                    return;
                }
                const float with = p->GetStat(STAT_AGILITY);
                p->SetSkill(SKILL_ENCHANTING, 0, 0);
                const float dropped = p->GetStat(STAT_AGILITY);
                p->SetSkill(SKILL_ENCHANTING, 525, 525);
                const float again = p->GetStat(STAT_AGILITY);
                p->SetSkill(SKILL_ENCHANTING, 0, 0);
                Unequip(*p, EQUIPMENT_SLOT_FINGER1);
                const float off = p->GetStat(STAT_AGILITY);
                Done(p, Judge("dropped", dropped == with - 40.0f, "with " + Num(int64(with)) + ", dropped " +
                              Num(int64(dropped))) + " | " +
                        Judge("again", again == with && off == bare, "again " + Num(int64(again)) + ", off " +
                              Num(int64(off)) + ", bare " + Num(int64(bare))));
            }
        };

        /// 4450: an enchanter 10 points short who has them from his race's passive (28877) keeps the ring's enchantment
        /// once over a stat reset, which takes that passive off and puts it back.
        class EnchantmentOverReset : public CraftScenario
        {
        public:
            EnchantmentOverReset() : CraftScenario("craft-profession-enchant-reset", 4450) {}

            void Prepare() override
            {
                Player* p = Stand();
                Item* ring = p ? Give(*p, 37151) : NULL;
                if (!ring)
                {
                    Done(p, "reset=INVALID(spawn or store failed)");
                    return;
                }
                const float bare = p->GetStat(STAT_AGILITY);
                ring->SetEnchantment(PERM_ENCHANTMENT_SLOT, 4079, 0, 0);
                p->SetSkill(SKILL_ENCHANTING, 465, 525);
                p->CastSpell(p, 28877, true);
                if (p->GetSkillValue(SKILL_ENCHANTING) != 475 || !Equip(*p, ring, EQUIPMENT_SLOT_FINGER1))
                {
                    Done(p, "reset=INVALID(skill " + Num(p->GetSkillValue(SKILL_ENCHANTING)) + ", or the ring was not worn)");
                    return;
                }
                const float with = p->GetStat(STAT_AGILITY);
                p->InitStatsForLevel(true);
                const float reset = p->GetStat(STAT_AGILITY);
                Unequip(*p, EQUIPMENT_SLOT_FINGER1);
                const float off = p->GetStat(STAT_AGILITY);
                Done(p, Judge("reset", with >= bare + 40.0f && reset == with && off == bare, "with " + Num(int64(with)) +
                              ", reset " + Num(int64(reset)) + ", off " + Num(int64(off)) + ", bare " + Num(int64(bare))));
            }
        };

        /// 4451: the skill an enchantment asks for is reached while its item is broken. Nothing is given until the item
        /// is mended, and nothing is taken off that was not given.
        class EnchantmentOnBrokenItem : public CraftScenario
        {
        public:
            EnchantmentOnBrokenItem() : CraftScenario("craft-profession-enchant-broken", 4451) {}

            void Prepare() override
            {
                Player* p = Stand();
                Item* chest = p ? Give(*p, kChest) : NULL;
                if (!chest)
                {
                    Done(p, "broken=INVALID(spawn or store failed)");
                    return;
                }
                const float bare = p->GetStat(STAT_AGILITY);
                const uint32 whole = chest->GetUInt32Value(ITEM_FIELD_MAXDURABILITY);
                chest->SetEnchantment(PERM_ENCHANTMENT_SLOT, 4079, 0, 0);
                p->SetSkill(SKILL_ENCHANTING, 474, 525);
                if (!Equip(*p, chest, EQUIPMENT_SLOT_CHEST))
                {
                    Done(p, "broken=INVALID(the chest was not worn)");
                    return;
                }
                p->DurabilityPointsLoss(chest, int32(whole));
                if (!chest->IsBroken())
                {
                    Done(p, "broken=INVALID(the chest did not break)");
                    return;
                }
                p->SetSkill(SKILL_ENCHANTING, 475, 525);
                const float broken = p->GetStat(STAT_AGILITY);
                p->DurabilityPointsLoss(chest, -int32(whole));
                const float mended = p->GetStat(STAT_AGILITY);

                p->DurabilityPointsLoss(chest, int32(whole));
                p->SetSkill(SKILL_ENCHANTING, 474, 525);
                p->SetSkill(SKILL_ENCHANTING, 475, 525);
                Unequip(*p, EQUIPMENT_SLOT_CHEST);
                chest->SetUInt32Value(ITEM_FIELD_DURABILITY, whole);
                p->SetSkill(SKILL_ENCHANTING, 0, 0);
                Equip(*p, chest, EQUIPMENT_SLOT_CHEST);
                Unequip(*p, EQUIPMENT_SLOT_CHEST);
                const float off = p->GetStat(STAT_AGILITY);
                Done(p, Judge("broken", broken == bare && mended == bare + 40.0f, "bare " + Num(int64(bare)) + ", broken " +
                              Num(int64(broken)) + ", mended " + Num(int64(mended))) + " | " +
                        Judge("off", off == bare, "off " + Num(int64(off))));
            }
        };

        /// 4449: a gem in the socket a blacksmith added (3723) works only while its wearer is a blacksmith.
        class AddedSocketNeedsSkill : public CraftScenario
        {
        public:
            AddedSocketNeedsSkill() : CraftScenario("craft-added-socket", 4449) {}

            void Prepare() override
            {
                Player* p = Stand();
                Item* gloves = p ? Give(*p, 37261) : NULL;
                if (!gloves || !Equip(*p, gloves, EQUIPMENT_SLOT_HANDS))
                {
                    Done(p, "smith=INVALID(spawn or wear failed)");
                    return;
                }
                const float plain = p->GetStat(STAT_STRENGTH);
                Unequip(*p, EQUIPMENT_SLOT_HANDS);
                gloves->SetEnchantment(PRISMATIC_ENCHANTMENT_SLOT, 3723, 0, 0);
                gloves->SetEnchantment(SOCK_ENCHANTMENT_SLOT, 3994, 0, 0);
                Equip(*p, gloves, EQUIPMENT_SLOT_HANDS);
                const float other = p->GetStat(STAT_STRENGTH);
                Unequip(*p, EQUIPMENT_SLOT_HANDS);
                p->SetSkill(SKILL_BLACKSMITHING, 400, 450);
                Equip(*p, gloves, EQUIPMENT_SLOT_HANDS);
                const float smith = p->GetStat(STAT_STRENGTH);
                Done(p, Judge("other", other == plain, "plain " + Num(int64(plain)) + ", worn " + Num(int64(other))) + " | " +
                        Judge("smith", smith > plain, "worn " + Num(int64(smith))));
            }
        };
    }

    void RegisterProfessionCraftScenarios(Runner& r)
    {
        r.Register(new ToolNeeded());
        r.Register(new LootCraftNeedsRoom());
        r.Register(new ItemCraftNeedsRoom());
        r.Register(new VellumEnchant());
        r.Register(new TradeWindowEnchant());
        r.Register(new SocketWithBonus());
        r.Register(new ProfessionGem());
        r.Register(new EnchantmentNeedsSkill());
        r.Register(new EnchantmentFollowsSkill());
        r.Register(new AddedSocketNeedsSkill());
        r.Register(new EnchantmentOverReset());
        r.Register(new EnchantmentOnBrokenItem());
    }
}
