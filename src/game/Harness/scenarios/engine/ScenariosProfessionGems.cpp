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
 * @file ScenariosProfessionGems.cpp
 * @brief Jewelcrafting and Inscription (4560 to 4569): gem cuts and their perfect gems, prospecting and milling,
 * glyphs made, learned and discovered, the Book of Glyph Mastery, and the trainer and loot rows behind them. Casts and
 * item uses are the client's packets.
 */

#include "Harness/Scenario.h"
#include "Harness/Harness.h"
#include "data/records/CreatureRecords.h"
#include "data/world/LootStore.h"
#include "data/world/ObjectMgr.h"
#include "economy/LootMgr.h"
#include "economy/SkillDiscovery.h"
#include "entities/item/Item.h"
#include "entities/player/Player.h"
#include "entities/player/PlayerRegistry.h"
#include "entities/player/inventory/InventoryMgr.h"
#include "session/WorldSession.h"
#include "session/handlers/spells/SpellHandlers.h"
#include "session/packets/spells/CastTargetsPacket.h"
#include "spells/pipeline/Spell.h"
#include "Opcodes.h"
#include "WorldPacket.h"

#include <algorithm>
#include <string>
#include <vector>

namespace Harness
{
    namespace
    {
        const Pt GP = { -3122.6f, -261.3f, 46.0f };

        const uint32 kGrinder = 20824;                      // Simple Grinder, the tool of a cut
        const uint32 kInkingSet = 39505;                    // Virtuoso Inking Set
        const uint32 kJasper = 52182;
        const uint32 kJaggedJasper = 52121;
        const uint32 kPerfectJaggedJasper = 52136;
        const uint32 kCutJaggedJasper = 73274;
        const uint32 kProspecting = 31252;
        const uint32 kMilling = 51005;
        const uint32 kObsidium = 53038;
        const uint32 kCinderbloom = 52983;
        const uint32 kAshenPigment = 61979;
        const uint32 kMinorResearch = 61288;
        const uint32 kNorthrendResearch = 61177;
        const uint32 kBook = 45912;                         // Book of Glyph Mastery
        const uint32 kBookSpell = 64323;

        std::string Num(int64 v) { return std::to_string(v); }

        std::string Judge(char const* name, bool ok, std::string const& seen)
        {
            return std::string(name) + (ok ? "=OK(" : "=BUG(") + seen + ")";
        }

        class GemsScenario : public Scenario
        {
        public:
            GemsScenario(char const* name, int order) : Scenario(name, order) {}
            bool UsesPlayer() const override { return true; }

        protected:
            /// A level 85 warrior with both crafts at 525, `off` yards along x, his cast failures heard.
            Player* Stand(float off = 0.0f)
            {
                Player* p = SpawnPlayer(GP.x + off, GP.y, Ground(GP.x + off, GP.y, GP.z), 0.0f);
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
                p->SetSkill(SKILL_JEWELCRAFTING, 525, 525);
                p->SetSkill(SKILL_INSCRIPTION, 525, 525);
                SessionOf(*p)->SetSocketlessSink(&GemsScenario::Heard, this);
                return p;
            }

            void Done(std::vector<ObjectGuid> const& players, std::string const& body)
            {
                for (ObjectGuid const& guid : players)
                {
                    if (Player* p = sPlayerRegistry.Find(guid))
                    {
                        SessionOf(*p)->SetSocketlessSink(NULL, NULL);
                    }
                }
                Verdict(body);
            }

            static bool Give(Player& p, uint32 entry, uint32 count = 1)
            {
                ItemPosCountVec dest;
                return p.CanStoreNewItem(NULL_BAG, NULL_SLOT, dest, entry, count) == EQUIP_ERR_OK &&
                       p.StoreNewItem(dest, entry, true);
            }

            static uint32 Held(Player& p, uint32 entry) { return p.GetInventoryMgr().GetItemCount(entry); }

            /// The client's CMSG_CAST_SPELL; `item` its item target, or the caster himself without one.
            void Cast(Player& p, uint32 spell, Item* item = NULL)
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
                WorldPacket packet(CMSG_CAST_SPELL, 64);
                packet << uint8(1) << uint32(spell) << uint32(0) << uint8(0);
                WriteCastTargets(packet, targets);
                SpellHandlers::HandleCastSpell(*SessionOf(p), packet);
            }

            /// The client's CMSG_USE_ITEM of an item he holds, with no target.
            static void Use(Player& p, uint32 itemEntry, uint32 spell)
            {
                Item* item = p.GetInventoryMgr().GetItemByEntry(itemEntry);
                if (!item)
                {
                    return;
                }
                SpellCastTargets targets;
                WorldPacket packet(CMSG_USE_ITEM, 32);
                packet << uint8(item->GetBagSlot()) << uint8(item->GetSlot()) << uint8(1) << uint32(spell);
                packet << item->GetObjectGuid() << uint32(0) << uint8(0);
                WriteCastTargets(packet, targets);
                SpellHandlers::HandleUseItem(*SessionOf(p), packet);
            }

            /// Teaches him every recipe `research` can still discover, and returns them.
            static std::vector<uint32> LearnAll(Player& p, uint32 research)
            {
                std::vector<uint32> learned;
                while (uint32 const spell = GetExplicitDiscoverySpell(research, &p))
                {
                    p.learnSpell(spell, false);
                    if (!p.HasSpell(spell))
                    {
                        break;
                    }
                    learned.push_back(spell);
                }
                return learned;
            }

            static bool Has(std::vector<uint32> const& spells, uint32 spell)
            {
                return std::find(spells.begin(), spells.end(), spell) != spells.end();
            }

            uint32 m_failure = 0;                           ///< the last SMSG_CAST_FAILED result
            uint32 m_customError = 0;                       ///< and its custom error, when it has one

        private:
            static void Heard(void* context, WorldPacket const& packet)
            {
                if (packet.GetOpcode() != SMSG_CAST_FAILED)
                {
                    return;
                }
                GemsScenario& self = *static_cast<GemsScenario*>(context);
                WorldPacket copy(packet);
                uint8 castCount = 0, result = 0;
                uint32 spell = 0;
                copy >> castCount >> spell >> result;
                self.m_failure = result;
                if (result == SPELL_FAILED_CUSTOM_ERROR)
                {
                    copy >> self.m_customError;
                }
            }
        };

        /// 4560: a gem cut by the client's cast takes its rough gem and makes the cut gem, or its perfect cut.
        class GemCut : public GemsScenario
        {
        public:
            GemCut() : GemsScenario("jewelcrafting-gem-cut", 4560) {}

            void Prepare() override
            {
                Player* p = Stand();
                if (!p || !Give(*p, kGrinder) || !Give(*p, kJasper))
                {
                    Done({}, "cut=INVALID(spawn or store failed)");
                    return;
                }
                p->learnSpell(kCutJaggedJasper, false);
                m_player = p->GetObjectGuid();
                Cast(*p, kCutJaggedJasper);
                At(12000, [this]()
                {
                    Player* p = sPlayerRegistry.Find(m_player);
                    if (!p)
                    {
                        Done({}, "cut=INVALID(the player was gone)");
                        return;
                    }
                    uint32 const made = Held(*p, kJaggedJasper) + Held(*p, kPerfectJaggedJasper);
                    Done({ m_player }, Judge("cut", made == 1 && !Held(*p, kJasper), "gems " + Num(made) + ", jasper " +
                                             Num(Held(*p, kJasper)) + ", answer " + Num(m_failure)));
                });
            }

        private:
            ObjectGuid m_player;
        };

        /// 4561: about one cut in five of an uncommon gem comes out perfect. 80 triggered cuts, ten at a time: some
        /// are perfect and most are not (no perfect at all in 80 has a chance of 2 in 100 million).
        class PerfectGem : public GemsScenario
        {
        public:
            PerfectGem() : GemsScenario("jewelcrafting-perfect-gem", 4561) {}

            static const uint32 kBatches = 8;
            static const uint32 kBatch = 10;

            void Prepare() override
            {
                Player* p = Stand();
                if (!p)
                {
                    Done({}, "perfect=INVALID(spawn failed)");
                    return;
                }
                m_player = p->GetObjectGuid();
                Cut();
                for (uint32 batch = 1; batch <= kBatches; ++batch)
                {
                    At(batch * 6000, [this, batch]()
                    {
                        Player* p = sPlayerRegistry.Find(m_player);
                        if (!p)
                        {
                            if (batch == kBatches)
                            {
                                Done({}, "perfect=INVALID(the player was gone)");
                            }
                            return;
                        }
                        uint32 const perfect = Held(*p, kPerfectJaggedJasper);
                        uint32 const plain = Held(*p, kJaggedJasper);
                        m_perfect += perfect;
                        m_plain += plain;
                        p->DestroyItemCount(kPerfectJaggedJasper, perfect, true);
                        p->DestroyItemCount(kJaggedJasper, plain, true);
                        if (batch < kBatches)
                        {
                            Cut();
                            return;
                        }
                        uint32 const all = kBatches * kBatch;
                        Done({ m_player }, Judge("perfect", m_perfect > 0 && m_perfect < all / 2 &&
                                                 m_perfect + m_plain == all,
                                                 "perfect " + Num(m_perfect) + ", plain " + Num(m_plain)));
                    });
                }
            }

        private:
            void Cut()
            {
                if (Player* p = sPlayerRegistry.Find(m_player))
                {
                    Give(*p, kJasper, kBatch);
                    for (uint32 i = 0; i < kBatch; ++i)
                    {
                        p->CastSpell(p, kCutJaggedJasper, true);
                    }
                }
            }

            ObjectGuid m_player;
            uint32 m_perfect = 0;
            uint32 m_plain = 0;
        };

        /// 4569: with every slot taken and room only on the stack of the plain cut, every cut gives the plain gem; a
        /// perfect one, which would find no room, is not rolled away with the stone.
        class PerfectGemNeedsRoom : public GemsScenario
        {
        public:
            PerfectGemNeedsRoom() : GemsScenario("jewelcrafting-perfect-gem-full-bags", 4569) {}

            static const uint32 kCuts = 19;                 // a stack of the plain cut holds 20

            void Prepare() override
            {
                Player* p = Stand();
                if (!p || !Give(*p, kJasper, 20) || !Give(*p, kJaggedJasper, 1))
                {
                    Done({}, "kept=INVALID(spawn or store failed)");
                    return;
                }
                while (Give(*p, 2853, 1))                   // Copper Bracers, one to a slot
                {
                }
                m_player = p->GetObjectGuid();
                Cut();
                At(6000, [this]() { Next(); });
                At(12000, [this]() { Next(); });
                At(18000, [this]()
                {
                    Player* p = sPlayerRegistry.Find(m_player);
                    Count(p);
                    Done({ m_player }, Judge("kept", m_plain == 3 * kCuts && !m_perfect,
                                             "plain " + Num(m_plain) + " of " + Num(3 * kCuts) + ", perfect " + Num(m_perfect)));
                });
            }

        private:
            void Cut()
            {
                Player* p = sPlayerRegistry.Find(m_player);
                for (uint32 i = 0; p && i < kCuts; ++i)
                {
                    p->CastSpell(p, kCutJaggedJasper, true);
                }
            }

            void Count(Player* p)
            {
                if (p)
                {
                    m_plain += Held(*p, kJaggedJasper) - 1;
                    m_perfect += Held(*p, kPerfectJaggedJasper);
                }
            }

            /// Counts the cuts, puts both stacks back as they began and cuts again.
            void Next()
            {
                Player* p = sPlayerRegistry.Find(m_player);
                Count(p);
                if (p)
                {
                    p->DestroyItemCount(kJaggedJasper, Held(*p, kJaggedJasper) - 1, true);
                    Give(*p, kJasper, 20 - Held(*p, kJasper));
                    Cut();
                }
            }

            ObjectGuid m_player;
            uint32 m_plain = 0;
            uint32 m_perfect = 0;
        };

        /// 4562: the client's Prospecting and Milling casts open the loot of the ore and of the herb; closing it
        /// takes five of each and gives gems and pigments.
        class ProspectAndMill : public GemsScenario
        {
        public:
            ProspectAndMill() : GemsScenario("jewelcrafting-prospect-and-mill", 4562) {}

            void Prepare() override
            {
                Player* p = Stand();
                if (!p || !Give(*p, kObsidium, 20) || !Give(*p, kCinderbloom, 20))
                {
                    Done({}, "prospected=INVALID(spawn or store failed)");
                    return;
                }
                p->learnSpell(kProspecting, false);
                p->learnSpell(kMilling, false);
                m_player = p->GetObjectGuid();
                Item* ore = p->GetInventoryMgr().GetItemByEntry(kObsidium);
                m_ore = ore->GetObjectGuid();
                Cast(*p, kProspecting, ore);
                At(12000, [this]()
                {
                    Player* p = sPlayerRegistry.Find(m_player);
                    Item* ore = p ? p->GetInventoryMgr().GetItemByGuid(m_ore) : NULL;
                    Item* herb = p ? p->GetInventoryMgr().GetItemByEntry(kCinderbloom) : NULL;
                    if (!ore || !herb)
                    {
                        Done({ m_player }, "prospected=INVALID(the player or item was gone)");
                        return;
                    }
                    bool const opened = ore->HasGeneratedLoot();
                    p->GetSession()->DoLootRelease(m_ore);
                    uint32 gems = 0;
                    for (uint32 gem = 52177; gem <= 52195; ++gem)
                    {
                        gems += Held(*p, gem);
                    }
                    // about one prospect in five holds no gem: how many come is judged by 4563
                    m_prospected = Judge("prospected", opened && Held(*p, kObsidium) == 15,
                                         "ore " + Num(Held(*p, kObsidium)) + ", gems " + Num(gems) + ", answer " +
                                         Num(m_failure));
                    m_herb = herb->GetObjectGuid();
                    Cast(*p, kMilling, herb);
                });
                At(24000, [this]()
                {
                    Player* p = sPlayerRegistry.Find(m_player);
                    Item* herb = p ? p->GetInventoryMgr().GetItemByGuid(m_herb) : NULL;
                    if (!herb)
                    {
                        Done({ m_player }, m_prospected + " | milled=INVALID(the player or item was gone)");
                        return;
                    }
                    bool const opened = herb->HasGeneratedLoot();
                    p->GetSession()->DoLootRelease(m_herb);
                    Done({ m_player }, m_prospected + " | " +
                         Judge("milled", opened && Held(*p, kCinderbloom) == 15 && Held(*p, kAshenPigment) >= 2,
                               "herbs " + Num(Held(*p, kCinderbloom)) + ", pigment " + Num(Held(*p, kAshenPigment)) +
                               ", answer " + Num(m_failure)));
                });
            }

        private:
            ObjectGuid m_player, m_ore, m_herb;
            std::string m_prospected;
        };

        /// 4563: how many a prospect and a milling give, over many rolls of their lists: a green gem of Obsidium or
        /// Elementium comes singly, Pyrite gives up to 3 Volatile Earth, Azshara's Veil up to 3 pigments. Kael'thas of
        /// Magisters' Terrace drops the three designs.
        class LootAmounts : public GemsScenario
        {
        public:
            LootAmounts() : GemsScenario("jewelcrafting-loot-amounts", 4563) {}

            void Prepare() override
            {
                Player* p = Stand();
                if (!p)
                {
                    Done({}, "amounts=INVALID(spawn failed)");
                    return;
                }

                std::vector<uint32> const greens = { 52177, 52178, 52179, 52180, 52181, 52182 };
                uint32 const obsidium = Most(*p, LootTemplates_Prospecting, kObsidium, greens);
                uint32 const elementium = Most(*p, LootTemplates_Prospecting, 52185, greens);
                uint32 const earth = Most(*p, LootTemplates_Prospecting, 52183, { 52327 });
                uint32 const veil = Most(*p, LootTemplates_Milling, 52985, { kAshenPigment });

                std::string designs;
                bool all = true;
                for (uint32 loot : { 24664u, 24857u })
                {
                    for (uint32 design : { 35304u, 35305u, 35307u })
                    {
                        // 3000 kills: a drop of 0.8 percent misses them all less than once in 10 billion runs
                        bool const seen = Drops(*p, loot, design, 3000);
                        all = all && seen;
                        designs += (seen ? " " : " no:") + Num(design);
                    }
                }

                Done({ p->GetObjectGuid() },
                     Judge("greens", obsidium == 1 && elementium == 1, "most " + Num(obsidium) + " and " +
                           Num(elementium)) + " | " +
                     Judge("earth", earth == 3, "most " + Num(earth)) + " | " +
                     Judge("veil", veil == 3, "most " + Num(veil)) + " | " +
                     Judge("designs", all, "seen" + designs));
            }

        private:
            /// The largest count of one of `items` in 300 rolls of the list.
            static uint32 Most(Player& p, LootStore const& store, uint32 entry, std::vector<uint32> const& items)
            {
                uint32 most = 0;
                for (uint32 i = 0; i < 300; ++i)
                {
                    Loot loot(&p);
                    loot.FillLoot(entry, store, &p, true);
                    for (LootItem const& item : loot.items)
                    {
                        if (std::find(items.begin(), items.end(), item.itemid) != items.end())
                        {
                            most = std::max<uint32>(most, item.count);
                        }
                    }
                }
                return most;
            }

            static bool Drops(Player& p, uint32 entry, uint32 itemId, uint32 kills)
            {
                for (uint32 i = 0; i < kills; ++i)
                {
                    Loot loot(&p);
                    loot.FillLoot(entry, LootTemplates_Creature, &p, false);
                    for (LootItem const& item : loot.items)
                    {
                        if (item.itemid == itemId)
                        {
                            return true;
                        }
                    }
                }
                return false;
            }
        };

        /// 4564: jewelcrafting trainers teach Stardust and not Brilliant Blood Garnet or spells of no recipe.
        class TrainerRows : public GemsScenario
        {
        public:
            TrainerRows() : GemsScenario("jewelcrafting-trainer-list", 4564) {}

            void Prepare() override
            {
                Player* p = Stand();
                TrainerSpellData const* list = sObjectMgr.GetNpcTrainerSpells(28701);
                TrainerSpellData const* scribe = sObjectMgr.GetNpcTrainerSpells(26916);
                if (!p || !list || !scribe)
                {
                    Done({}, "trainer=INVALID(no player or list)");
                    return;
                }
                Done({ p->GetObjectGuid() },
                     Judge("stardust", list->Find(73622) != NULL, "Stardust") + " | " +
                     Judge("vendor-only", !list->Find(28903) && !list->Find(28938) && !list->Find(53834) &&
                           list->Find(28905), "28903 " + Num(list->Find(28903) != NULL) + ", 28938 " +
                           Num(list->Find(28938) != NULL) + ", 53834 " + Num(list->Find(53834) != NULL)) + " | " +
                     Judge("research-only", !scribe->Find(57032), "57032 " + Num(scribe->Find(57032) != NULL)));
            }
        };

        /// 4565: a glyph made from its inks and learned from the item it made.
        class GlyphMadeAndLearned : public GemsScenario
        {
        public:
            GlyphMadeAndLearned() : GemsScenario("inscription-glyph-made-and-learned", 4565) {}

            void Prepare() override
            {
                Player* p = Stand();
                if (!p || !Give(*p, kInkingSet) || !Give(*p, 43126, 3) || !Give(*p, 10648))
                {
                    Done({}, "made=INVALID(spawn or store failed)");
                    return;
                }
                p->learnSpell(64255, false);                // Glyph of Furious Sundering
                m_player = p->GetObjectGuid();
                Cast(*p, 64255);
                At(12000, [this]()
                {
                    Player* p = sPlayerRegistry.Find(m_player);
                    if (!p)
                    {
                        return;
                    }
                    m_made = Judge("made", Held(*p, 45793) == 1 && !Held(*p, 43126),
                                   "glyphs " + Num(Held(*p, 45793)) + ", answer " + Num(m_failure));
                    Use(*p, 45793, 483);
                });
                At(24000, [this]()
                {
                    Player* p = sPlayerRegistry.Find(m_player);
                    if (!p)
                    {
                        Done({}, "learned=INVALID(the player was gone)");
                        return;
                    }
                    Done({ m_player }, m_made + " | " +
                         Judge("learned", p->HasSpell(63949) && !Held(*p, 45793),
                               "knows " + Num(p->HasSpell(63949)) + ", answer " + Num(m_failure)));
                });
            }

        private:
            ObjectGuid m_player;
            std::string m_made;
        };

        /// 4566: Minor Inscription Research teaches one glyph he does not know, Glyph of Shadow and Glyph of
        /// Righteousness among them; a scribe who knows them all still gets his scrolls and learns nothing.
        class MinorResearch : public GemsScenario
        {
        public:
            MinorResearch() : GemsScenario("inscription-minor-research", 4566) {}

            void Prepare() override
            {
                Player* one = Stand();
                Player* full = one ? Stand(2.0f) : NULL;
                if (!full || !Materials(*one) || !Materials(*full))
                {
                    Done({}, "taught=INVALID(spawn or store failed)");
                    return;
                }
                std::vector<uint32> const all = LearnAll(*one, kMinorResearch);
                m_listed = Judge("listed", Has(all, 107907) && Has(all, 57032),
                                 "glyphs " + Num(all.size()) + ", Shadow " + Num(Has(all, 107907)) +
                                 ", Righteousness " + Num(Has(all, 57032)));
                one->removeSpell(107907);
                LearnAll(*full, kMinorResearch);
                m_one = one->GetObjectGuid();
                m_full = full->GetObjectGuid();
                for (Player* p : { one, full })
                {
                    p->learnSpell(kMinorResearch, false);
                    Cast(*p, kMinorResearch);
                }
                At(12000, [this]()
                {
                    Player* one = sPlayerRegistry.Find(m_one);
                    Player* full = sPlayerRegistry.Find(m_full);
                    if (!one || !full)
                    {
                        Done({ m_one, m_full }, "taught=INVALID(a player was gone)");
                        return;
                    }
                    Done({ m_one, m_full }, m_listed + " | " +
                         Judge("taught", one->HasSpell(107907) && !Held(*one, 39469),
                               "knows " + Num(one->HasSpell(107907)) + ", ink " + Num(Held(*one, 39469)) +
                               ", answer " + Num(m_failure)) + " | " +
                         Judge("all-known", !Held(*full, 39469) && !GetExplicitDiscoverySpell(kMinorResearch, full),
                               "ink " + Num(Held(*full, 39469))));
                });
            }

        private:
            static bool Materials(Player& p)
            {
                return Give(p, kInkingSet) && Give(p, 39469) && Give(p, 39354, 2);
            }

            ObjectGuid m_one, m_full;
            std::string m_listed;
        };

        /// 4567: Northrend Inscription Research also teaches Glyph of Frost Armor and Glyph of Unleashed Lightning.
        class NorthrendResearch : public GemsScenario
        {
        public:
            NorthrendResearch() : GemsScenario("inscription-northrend-research", 4567) {}

            void Prepare() override
            {
                Player* p = Stand();
                if (!p || !Give(*p, kInkingSet) || !Give(*p, 43126, 3) || !Give(*p, 43127) || !Give(*p, 39502, 5))
                {
                    Done({}, "taught=INVALID(spawn or store failed)");
                    return;
                }
                std::vector<uint32> const all = LearnAll(*p, kNorthrendResearch);
                m_listed = Judge("listed", Has(all, 98398) && Has(all, 101057),
                                 "glyphs " + Num(all.size()) + ", Frost Armor " + Num(Has(all, 98398)) +
                                 ", Unleashed Lightning " + Num(Has(all, 101057)));
                p->removeSpell(98398);
                p->learnSpell(kNorthrendResearch, false);
                m_player = p->GetObjectGuid();
                Cast(*p, kNorthrendResearch);
                At(12000, [this]()
                {
                    Player* p = sPlayerRegistry.Find(m_player);
                    if (!p)
                    {
                        Done({}, "taught=INVALID(the player was gone)");
                        return;
                    }
                    Done({ m_player }, m_listed + " | " +
                         Judge("taught", p->HasSpell(98398) && !Held(*p, 43127),
                               "knows " + Num(p->HasSpell(98398)) + ", answer " + Num(m_failure)));
                });
            }

        private:
            ObjectGuid m_player;
            std::string m_listed;
        };

        /// 4568: the Book of Glyph Mastery teaches one of its glyphs and is used up; a scribe who knows them all
        /// keeps it and is told he has learned everything from it (custom error 62).
        class GlyphBook : public GemsScenario
        {
        public:
            GlyphBook() : GemsScenario("inscription-glyph-book", 4568) {}

            void Prepare() override
            {
                Player* one = Stand();
                Player* full = one ? Stand(2.0f) : NULL;
                if (!full || !Give(*one, kBook) || !Give(*full, kBook))
                {
                    Done({}, "read=INVALID(spawn or store failed)");
                    return;
                }
                std::vector<uint32> const all = LearnAll(*one, kBookSpell);
                if (all.empty())
                {
                    Done({}, "read=INVALID(the book teaches nothing)");
                    return;
                }
                m_missing = all.front();
                one->removeSpell(m_missing);
                LearnAll(*full, kBookSpell);
                m_one = one->GetObjectGuid();
                m_full = full->GetObjectGuid();
                Use(*one, kBook, kBookSpell);
                At(12000, [this]()
                {
                    Player* one = sPlayerRegistry.Find(m_one);
                    Player* full = sPlayerRegistry.Find(m_full);
                    if (!one || !full)
                    {
                        Done({ m_one, m_full }, "read=INVALID(a player was gone)");
                        return;
                    }
                    m_read = Judge("read", one->HasSpell(m_missing) && !Held(*one, kBook),
                                   "knows " + Num(one->HasSpell(m_missing)) + ", books " + Num(Held(*one, kBook)));
                    m_failure = 0;
                    m_customError = 0;
                    Use(*full, kBook, kBookSpell);
                });
                At(24000, [this]()
                {
                    Player* full = sPlayerRegistry.Find(m_full);
                    if (!full)
                    {
                        Done({ m_one }, "kept=INVALID(the player was gone)");
                        return;
                    }
                    Done({ m_one, m_full }, m_read + " | " +
                         Judge("kept", Held(*full, kBook) == 1 && m_failure == SPELL_FAILED_CUSTOM_ERROR &&
                               m_customError == SPELL_FAILED_CUSTOM_ERROR_62,
                               "books " + Num(Held(*full, kBook)) + ", answer " + Num(m_failure) + "/" +
                               Num(m_customError)));
                });
            }

        private:
            ObjectGuid m_one, m_full;
            uint32 m_missing = 0;
            std::string m_read;
        };
    }

    void RegisterProfessionGemsScenarios(Runner& r)
    {
        r.Register(new GemCut());
        r.Register(new PerfectGem());
        r.Register(new PerfectGemNeedsRoom());
        r.Register(new ProspectAndMill());
        r.Register(new LootAmounts());
        r.Register(new TrainerRows());
        r.Register(new GlyphMadeAndLearned());
        r.Register(new MinorResearch());
        r.Register(new NorthrendResearch());
        r.Register(new GlyphBook());
    }
}
