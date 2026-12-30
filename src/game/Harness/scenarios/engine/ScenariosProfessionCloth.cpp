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
 * @file ScenariosProfessionCloth.cpp
 * @brief Tailoring and Engineering (4600 to 4610, 4612, 4613): the recipes a trainer teaches for an achievement or to one
 * class, the engineering specializations, teleporters and rockets, a craft of each, embroidery and a tinker.
 */

#include "Harness/Scenario.h"
#include "Harness/Harness.h"
#include "data/dbc/DBCStores.h"
#include "data/world/ObjectMgr.h"
#include "data/world/QuestDef.h"
#include "entities/creature/Creature.h"
#include "entities/item/Item.h"
#include "entities/object/GossipDef.h"
#include "entities/player/Player.h"
#include "entities/player/PlayerRegistry.h"
#include "entities/player/achievements/AchievementMgr.h"
#include "entities/player/inventory/InventoryMgr.h"
#include "entities/player/quests/QuestStatusMgr.h"
#include "entities/unit/UnitAuras.h"
#include "persistence/characters/CharacterRepository.h"
#include "persistence/characters/quests/QuestStatusRepository.h"
#include "session/OpcodeTable.h"
#include "session/WorldSession.h"
#include "session/handlers/entities/NpcHandlers.h"
#include "session/handlers/entities/QuestHandlers.h"
#include "session/handlers/entities/SkillHandlers.h"
#include "session/handlers/economy/LootHandlers.h"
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
        const Pt TP = { -3122.6f, -261.3f, 46.0f };

        uint32 const kGnomish = 20219;
        uint32 const kGoblin = 20222;
        uint32 const kGnomishQuest = 29477;
        uint32 const kGoblinQuest = 29475;
        uint32 const kShamanGoggles[] = { 41315, 41316, 56487, 81720 };
        uint32 const kLentnerGoggles[] = { 41314, 56574, 61482, 81716 };
        uint32 const kTailorTrainer = 28699;                ///< Charles Worth
        uint32 const kEngineerTrainer = 5518;               ///< Lilliam Sparkspindle

        std::string Num(int64 v) { return std::to_string(v); }

        std::string Judge(char const* name, bool ok, std::string const& seen)
        {
            return std::string(name) + (ok ? "=OK(" : "=BUG(") + seen + ")";
        }

        class ClothScenario : public Scenario
        {
        public:
            ClothScenario(char const* name, int order) : Scenario(name, order) {}
            bool UsesPlayer() const override { return true; }

        protected:
            /// A level 85 player `off` yards along x with `skill` at `value`, or without it at 0.
            Player* Stand(uint32 skill, uint32 value, float off = 0.0f, uint8 classId = CLASS_WARRIOR)
            {
                Player* p = SpawnPlayer(TP.x + off, TP.y, Ground(TP.x + off, TP.y, TP.z), 0.0f, classId);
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
                if (value)
                {
                    p->SetSkill(uint16(skill), uint16(value), 525);
                }
                p->SetMoney(10000000);
                return p;
            }

            Creature* Near(uint32 entry)
            {
                return Spawn(entry, TP.x + 2.0f, TP.y, Ground(TP.x + 2.0f, TP.y, TP.z), 3.14f);
            }

            static void Buy(Player& p, Creature& trainer, uint32 spell)
            {
                WorldPacket data(CMSG_TRAINER_BUY_SPELL, 16);
                data << trainer.GetObjectGuid() << uint32(0) << uint32(spell);
                NpcHandlers::HandleTrainerBuySpell(*SessionOf(p), data);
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

            /// The client's CMSG_CAST_SPELL; `item` its item target, or the caster himself without one.
            static void Cast(Player& p, uint32 spell, Item* item = NULL)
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

            /// The client's CMSG_USE_ITEM of an item he holds or wears, with no target.
            static void Use(Player& p, Item* item, uint32 spell)
            {
                if (!item)
                {
                    return;
                }
                SpellCastTargets targets;
                targets.setUnitTarget(&p);
                WorldPacket packet(CMSG_USE_ITEM, 32);
                packet << uint8(item->GetBagSlot()) << uint8(item->GetSlot()) << uint8(1) << uint32(spell);
                packet << item->GetObjectGuid() << uint32(0) << uint8(0);
                WriteCastTargets(packet, targets);
                SpellHandlers::HandleUseItem(*SessionOf(p), packet);
            }

            static bool Wear(Player& p, Item* item, uint8 slot)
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

            /// The spell of the first effect of `type` of the permanent or tinker enchantment `item` carries in `slot`.
            static uint32 EnchantSpell(Item const& item, EnchantmentSlot slot, uint32 type)
            {
                SpellItemEnchantmentEntry const* entry =
                    sSpellItemEnchantmentStore.LookupEntry(item.GetEnchantmentId(slot));
                for (uint32 i = 0; entry && i < 3; ++i)
                {
                    if (entry->Effect[i] == type)
                    {
                        return entry->EffectArg[i];
                    }
                }
                return 0;
            }
        };

        /// 4600: Wispcloak and Deathchill Cloak are taught by a trainer to a tailor who has earned Northrend
        /// Dungeonmaster, or Loremaster of Northrend, and to no other.
        class CloakAchievements : public ClothScenario
        {
        public:
            CloakAchievements() : ClothScenario("tailoring-cloaks-need-achievement", 4600) {}

            void Prepare() override
            {
                Player* p = Stand(SKILL_TAILORING, 525);
                Creature* trainer = Near(kTailorTrainer);
                if (!p || !trainer)
                {
                    Verdict("without=INVALID(spawn failed)");
                    return;
                }
                Buy(*p, *trainer, 56016);
                Buy(*p, *trainer, 56017);
                bool const without = !p->HasSpell(56016) && !p->HasSpell(56017);
                LoginAchievementRow dungeons;
                dungeons.achievement = 1288;
                dungeons.date = 1;
                LoginAchievementRow lore;
                lore.achievement = p->GetTeam() == HORDE ? 1360 : 41;
                lore.date = 1;
                p->GetAchievementMgr().LoadFromDB({ dungeons }, {});
                Buy(*p, *trainer, 56016);
                Buy(*p, *trainer, 56017);
                bool const first = p->HasSpell(56016) && !p->HasSpell(56017);
                p->GetAchievementMgr().LoadFromDB({ lore }, {});
                Buy(*p, *trainer, 56017);
                Verdict(Judge("without", without, "neither taught " + Num(without)) + " | " +
                        Judge("dungeons", first, "Wispcloak alone " + Num(first)) + " | " +
                        Judge("lore", p->HasSpell(56017), "Deathchill Cloak " + Num(p->HasSpell(56017))));
            }
        };

        /// 4601: an engineering trainer teaches a shaman the four goggles of his class, and a warrior none.
        class ShamanGoggles : public ClothScenario
        {
        public:
            ShamanGoggles() : ClothScenario("engineering-shaman-goggles", 4601) {}

            void Prepare() override
            {
                Player* shaman = Stand(SKILL_ENGINEERING, 525, 0.0f, CLASS_SHAMAN);
                Player* warrior = Stand(SKILL_ENGINEERING, 525, 4.0f);
                Creature* trainer = Near(kEngineerTrainer);
                if (!shaman || !warrior || !trainer)
                {
                    Verdict("shaman=INVALID(spawn failed)");
                    return;
                }
                uint32 learned = 0, refused = 0;
                for (uint32 spell : kShamanGoggles)
                {
                    Buy(*shaman, *trainer, spell);
                    Buy(*warrior, *trainer, spell);
                    learned += shaman->HasSpell(spell) ? 1 : 0;
                    refused += warrior->HasSpell(spell) ? 0 : 1;
                }
                Verdict(Judge("shaman", learned == 4, Num(learned) + " of 4 learned") + " | " +
                        Judge("warrior", refused == 4, Num(refused) + " of 4 refused"));
            }
        };

        /// 4602: Tana Lentner teaches her four goggles to an engineer for money, and to no one without Engineering.
        class LentnerGoggles : public ClothScenario
        {
        public:
            LentnerGoggles() : ClothScenario("engineering-goggles-need-the-skill", 4602) {}

            void Prepare() override
            {
                Player* without = Stand(SKILL_ENGINEERING, 0, 0.0f, CLASS_SHAMAN);
                Player* engineer = Stand(SKILL_ENGINEERING, 525, 4.0f, CLASS_SHAMAN);
                Creature* trainer = Near(52636);
                if (!without || !engineer || !trainer)
                {
                    Verdict("without=INVALID(spawn failed)");
                    return;
                }
                uint32 refused = 0, learned = 0;
                uint64 const money = engineer->GetMoney();
                for (uint32 spell : kLentnerGoggles)
                {
                    Buy(*without, *trainer, spell);
                    Buy(*engineer, *trainer, spell);
                    refused += without->HasSpell(spell) ? 0 : 1;
                    learned += engineer->HasSpell(spell) ? 1 : 0;
                }
                uint64 const paid = money - engineer->GetMoney();
                Verdict(Judge("without", refused == 4, Num(refused) + " of 4 refused") + " | " +
                        Judge("engineer", learned == 4 && paid > 0, Num(learned) + " of 4 learned, paid " + Num(paid)));
            }
        };

        /// What the specialization scenarios share: the two quests and the spellbook's unlearning.
        class SpecializationScenario : public ClothScenario
        {
        public:
            SpecializationScenario(char const* name, int order) : ClothScenario(name, order) {}

        protected:
            static bool Offered(Player& p, uint32 quest)
            {
                Quest const* info = sObjectMgr.GetQuestTemplate(quest);
                return info && p.CanTakeQuest(info, false);
            }

            static void Reward(Player& p, uint32 quest)
            {
                if (Quest const* info = sObjectMgr.GetQuestTemplate(quest))
                {
                    p.RewardQuest(info, 0, &p, false);
                }
            }

            /// CMSG_UNLEARN_SPECIALIZATION; 0 is Gnomish Engineer in the client's table.
            static void ForgetGnomish(Player& p)
            {
                WorldPacket data(CMSG_UNLEARN_SPECIALIZATION, 4);
                data << uint32(0);
                SkillHandlers::HandleUnlearnSpecialization(*SessionOf(p), data);
            }
        };

        /// 4603: one specialization at a time. The Goblin quest, accepted and complete, cannot be turned in by one who
        /// meanwhile became Gnomish Engineer, and neither quest is offered to him; after unlearning it both are, and the
        /// turn-in makes him Goblin Engineer.
        class OneSpecialization : public SpecializationScenario
        {
        public:
            OneSpecialization() : SpecializationScenario("engineering-one-specialization", 4603) {}

            void Prepare() override
            {
                Player* p = Stand(SKILL_ENGINEERING, 300);
                Creature* trainer = Near(kEngineerTrainer);
                if (!p || !trainer)
                {
                    Verdict("held=INVALID(spawn failed)");
                    return;
                }
                m_player = p->GetObjectGuid();
                WorldPacket accept(CMSG_QUESTGIVER_ACCEPT_QUEST, 16);
                accept << trainer->GetObjectGuid() << uint32(kGoblinQuest) << uint32(0);
                QuestHandlers::HandleQuestgiverAcceptQuest(*SessionOf(*p), accept);
                Give(*p, 4394, 20);
                Give(*p, 10507, 20);
                Give(*p, 4384, 5);
                Reward(*p, kGnomishQuest);
                At(8000, [this]() { HeldOne(); });
                At(16000, [this]() { Changed(); });
            }

        private:
            void HeldOne()
            {
                Player* p = sPlayerRegistry.Find(m_player);
                Quest const* goblin = sObjectMgr.GetQuestTemplate(kGoblinQuest);
                if (!p || !goblin)
                {
                    Verdict("held=INVALID(the player or the quest was gone)");
                    return;
                }
                bool const gnome = p->HasSpell(kGnomish);
                bool const complete = p->GetQuestStatusMgr().GetQuestStatus(kGoblinQuest) == QUEST_STATUS_COMPLETE;
                bool const none = !Offered(*p, kGnomishQuest);
                bool const turnIn = p->CanRewardQuest(goblin, false);
                m_body = Judge("held", gnome && complete && none && !turnIn, "gnomish " + Num(gnome) +
                               ", accepted and complete " + Num(complete) + ", none offered " + Num(none) +
                               ", turn-in " + Num(turnIn));
                ForgetGnomish(*p);
                bool const again = !p->HasSpell(kGnomish) && Offered(*p, kGnomishQuest) &&
                                   p->CanRewardQuest(goblin, false);
                m_body += " | " + Judge("again", again, "offered and turn-in after unlearning " + Num(again));
                Reward(*p, kGoblinQuest);
            }

            void Changed()
            {
                Player* p = sPlayerRegistry.Find(m_player);
                if (!p)
                {
                    Verdict("held=INVALID(the player was gone)");
                    return;
                }
                bool const changed = p->HasSpell(kGoblin) && !p->HasSpell(kGnomish);
                Verdict(m_body + " | " + Judge("changed", changed, "Goblin Engineer " + Num(p->HasSpell(kGoblin))));
            }

            ObjectGuid m_player;
            std::string m_body;
        };

        /// 4604: an unlearned specialization stays unlearned when the rewarded quests' spells are restored (at every
        /// login), and unlearning Engineering takes it along.
        class SpecializationStaysUnlearned : public SpecializationScenario
        {
        public:
            SpecializationStaysUnlearned() :
                SpecializationScenario("engineering-specialization-stays-unlearned", 4604) {}

            void Prepare() override
            {
                Player* one = Stand(SKILL_ENGINEERING, 300);
                Player* all = Stand(SKILL_ENGINEERING, 300, 2.0f);
                if (!one || !all)
                {
                    Verdict("alone=INVALID(spawn failed)");
                    return;
                }
                m_one = one->GetObjectGuid();
                m_all = all->GetObjectGuid();
                Reward(*one, kGnomishQuest);
                Reward(*all, kGnomishQuest);
                At(8000, [this]() { Look(); });
            }

        private:
            void Look()
            {
                Player* one = sPlayerRegistry.Find(m_one);
                Player* all = sPlayerRegistry.Find(m_all);
                if (!one || !all || !one->HasSpell(kGnomish) || !all->HasSpell(kGnomish))
                {
                    Verdict("alone=INVALID(a player was gone, or the reward taught nothing)");
                    return;
                }
                ForgetGnomish(*one);
                bool const kept = one->HasSkill(SKILL_ENGINEERING);
                one->learnQuestRewardedSpells();
                bool const alone = kept && !one->HasSpell(kGnomish);

                WorldPacket data(CMSG_UNLEARN_SKILL, 4);
                data << uint32(SKILL_ENGINEERING);
                SkillHandlers::HandleUnlearnSkill(*SessionOf(*all), data);
                bool const gone = !all->HasSpell(kGnomish);
                all->learnQuestRewardedSpells();
                bool const stays = gone && !all->HasSpell(kGnomish);
                Verdict(Judge("alone", alone, "skill kept " + Num(kept) + ", specialization back " +
                              Num(one->HasSpell(kGnomish))) + " | " +
                        Judge("withSkill", stays, "gone " + Num(gone) + ", specialization back " +
                              Num(all->HasSpell(kGnomish))));
            }

            ObjectGuid m_one;
            ObjectGuid m_all;
        };

        /// 4605: a specialization quest turned in while it could be done once is saved as complete and rewarded. At
        /// login it takes no place in the quest log of one who holds the specialization.
        class SpecializationQuestLeavesTheLog : public SpecializationScenario
        {
        public:
            SpecializationQuestLeavesTheLog() :
                SpecializationScenario("engineering-quest-done-before-leaves-the-log", 4605) {}

            void Prepare() override
            {
                Player* p = Stand(SKILL_ENGINEERING, 300);
                if (!p)
                {
                    Verdict("log=INVALID(spawn failed)");
                    return;
                }
                p->learnSpell(kGnomish, false);
                QuestStatusRow row;
                row.quest = kGnomishQuest;
                row.status = QUEST_STATUS_COMPLETE;
                row.rewarded = 1;
                p->_LoadQuestStatus({ row });
                uint16 const slot = p->FindQuestSlot(kGnomishQuest);
                Verdict(Judge("log", slot >= MAX_QUEST_LOG_SIZE, "slot " + Num(slot)));
            }
        };

        /// 4606: each teleporter is used only by an engineer of its specialization.
        class TeleportersNeedSpecialization : public ClothScenario
        {
        public:
            TeleportersNeedSpecialization() : ClothScenario("engineering-teleporters-need-specialization", 4606) {}

            void Prepare() override
            {
                Player* gnome = Stand(SKILL_ENGINEERING, 525);
                Player* goblin = Stand(SKILL_ENGINEERING, 525, 2.0f);
                if (!gnome || !goblin)
                {
                    Verdict("gnomish=INVALID(spawn failed)");
                    return;
                }
                gnome->learnSpell(kGnomish, false);
                goblin->learnSpell(kGoblin, false);
                Verdict(Check("gnomish", *gnome, *goblin, 18986) + " | " + Check("gnomish70", *gnome, *goblin, 30544) +
                        " | " + Check("goblin", *goblin, *gnome, 18984) + " | " +
                        Check("goblin70", *goblin, *gnome, 30542));
            }

        private:
            static std::string Check(char const* name, Player& holder, Player& other, uint32 entry)
            {
                Item* mine = Give(holder, entry);
                Item* theirs = Give(other, entry);
                if (!mine || !theirs)
                {
                    return std::string(name) + "=INVALID(store failed)";
                }
                uint32 const with = holder.CanUseItem(mine);
                uint32 const without = other.CanUseItem(theirs);
                return Judge(name, with == EQUIP_ERR_OK && without != EQUIP_ERR_OK,
                             "with " + Num(with) + ", without " + Num(without));
            }
        };

        /// 4607: Zap Farflinger in Everlook teaches the Dimensional Ripper to a Goblin Engineer of skill 260 who asks
        /// him, and to no one else.
        class TransporterFromGossip : public ClothScenario
        {
        public:
            TransporterFromGossip() : ClothScenario("engineering-ripper-from-gossip", 4607) {}

            void Prepare() override
            {
                Player* goblin = Stand(SKILL_ENGINEERING, 260);
                Player* plain = Stand(SKILL_ENGINEERING, 260, 4.0f);
                Creature* zap = Near(14742);
                if (!goblin || !plain || !zap)
                {
                    Verdict("taught=INVALID(spawn failed)");
                    return;
                }
                goblin->learnSpell(kGoblin, false);
                m_goblin = goblin->GetObjectGuid();
                m_plain = plain->GetObjectGuid();
                Ask(*goblin, zap->GetObjectGuid());
                Ask(*plain, zap->GetObjectGuid());
                At(10000, [this]()
                {
                    Player* goblin = sPlayerRegistry.Find(m_goblin);
                    Player* plain = sPlayerRegistry.Find(m_plain);
                    if (!goblin || !plain)
                    {
                        Verdict("taught=INVALID(a player was gone)");
                        return;
                    }
                    Verdict(Judge("taught", goblin->HasSpell(23486), "goblin knows " + Num(goblin->HasSpell(23486))) +
                            " | " + Judge("refused", !plain->HasSpell(23486),
                                          "without the specialization " + Num(plain->HasSpell(23486))));
                });
            }

        private:
            static void Ask(Player& p, ObjectGuid npc)
            {
                WorldPacket hello(CMSG_GOSSIP_HELLO, 8);
                hello << npc;
                NpcHandlers::HandleGossipHello(*SessionOf(p), hello);
                WorldPacket select(CMSG_GOSSIP_SELECT_OPTION, 8 + 4 + 4);
                select << npc << uint32(p.PlayerTalkClass->GetGossipMenu().GetMenuId()) << uint32(0);
                NpcHandlers::HandleGossipSelectOption(*SessionOf(p), select);
            }

            ObjectGuid m_goblin;
            ObjectGuid m_plain;
        };

        /// 4608: the Lunar Festival's Small Rocket Recipes open into three schematics, and a used one teaches its
        /// rocket.
        class RocketRecipes : public ClothScenario
        {
        public:
            RocketRecipes() : ClothScenario("engineering-rocket-recipes", 4608) {}

            void Prepare() override
            {
                Player* p = Stand(SKILL_ENGINEERING, 300);
                Item* bundle = p ? Give(*p, 21740) : NULL;
                if (!bundle)
                {
                    Verdict("opened=INVALID(spawn or store failed)");
                    return;
                }
                m_player = p->GetObjectGuid();
                WorldPacket open(CMSG_OPEN_ITEM, 2);
                open << uint8(bundle->GetBagSlot()) << uint8(bundle->GetSlot());
                SpellHandlers::HandleOpenItem(*SessionOf(*p), open);
                for (uint8 slot = 0; slot < 3; ++slot)
                {
                    WorldPacket take(CMSG_AUTOSTORE_LOOT_ITEM, 1);
                    take << uint8(slot);
                    LootHandlers::HandleAutostoreLootItem(*SessionOf(*p), take);
                }
                m_schematics = Held(*p, 21724) + Held(*p, 21725) + Held(*p, 21726);
                At(2000, [this]()
                {
                    if (Player* p = sPlayerRegistry.Find(m_player))
                    {
                        Use(*p, p->GetInventoryMgr().GetItemByEntry(21724), 483);
                    }
                });
                At(10000, [this]()
                {
                    Player* p = sPlayerRegistry.Find(m_player);
                    if (!p)
                    {
                        Verdict("opened=INVALID(the player was gone)");
                        return;
                    }
                    Verdict(Judge("opened", m_schematics == 3, Num(m_schematics) + " of 3 schematics") + " | " +
                            Judge("taught", p->HasSpell(26416), "Small Blue Rocket " + Num(p->HasSpell(26416))));
                });
            }

        private:
            ObjectGuid m_player;
            uint32 m_schematics = 0;
        };

        /// 4609: by the client's cast, a tailor makes a Bolt of Embersilk Cloth, and a shaman engineer the
        /// Electroflux Sight Enhancers with his hammer, only at an anvil.
        class CraftsByCast : public ClothScenario
        {
        public:
            CraftsByCast() : ClothScenario("tailoring-and-engineering-craft", 4609) {}

            void Prepare() override
            {
                Player* tailor = Stand(SKILL_TAILORING, 525);
                Player* engineer = Stand(SKILL_ENGINEERING, 525, 20.0f, CLASS_SHAMAN);
                if (!tailor || !engineer || !Give(*tailor, 53010, 5) || !Give(*engineer, 5956) ||
                    !Give(*engineer, 41163, 8) || !Give(*engineer, 38425, 4) || !Give(*engineer, 36921, 2) ||
                    !Give(*engineer, 35623, 4) || !Give(*engineer, 43102))
                {
                    Verdict("bolt=INVALID(spawn or store failed)");
                    return;
                }
                tailor->learnSpell(74964, false);
                engineer->learnSpell(56487, false);
                m_tailor = tailor->GetObjectGuid();
                m_engineer = engineer->GetObjectGuid();
                Cast(*tailor, 74964);
                Cast(*engineer, 56487);                     // no anvil yet
                At(15000, [this]()
                {
                    Player* p = sPlayerRegistry.Find(m_engineer);
                    if (!p)
                    {
                        return;
                    }
                    m_bare = Held(*p, 42555);
                    p->SummonGameObject(1744, p->Where().X() + 1.0f, p->Where().Y(), p->Where().Z(), 0.0f, 0);
                });
                At(17000, [this]()
                {
                    if (Player* p = sPlayerRegistry.Find(m_engineer))
                    {
                        Cast(*p, 56487);
                    }
                });
                At(50000, [this]()
                {
                    Player* tailor = sPlayerRegistry.Find(m_tailor);
                    Player* engineer = sPlayerRegistry.Find(m_engineer);
                    if (!tailor || !engineer)
                    {
                        Verdict("bolt=INVALID(a player was gone)");
                        return;
                    }
                    Verdict(Judge("bolt", Held(*tailor, 53643) == 1 && !Held(*tailor, 53010),
                                  "bolts " + Num(Held(*tailor, 53643))) + " | " +
                            Judge("noAnvil", !m_bare, "made " + Num(m_bare)) + " | " +
                            Judge("goggles", Held(*engineer, 42555) == 1, "made " + Num(Held(*engineer, 42555))));
                });
            }

        private:
            ObjectGuid m_tailor;
            ObjectGuid m_engineer;
            uint32 m_bare = 0;
        };

        /// 4610: a tailor embroiders his cloak (Lightweave) and wearing it gives him the embroidery's effect.
        class Embroidery : public ClothScenario
        {
        public:
            Embroidery() : ClothScenario("tailoring-embroidery", 4610) {}

            void Prepare() override
            {
                Player* p = Stand(SKILL_TAILORING, 525);
                Item* cloak = p ? Give(*p, 55858) : NULL;
                if (!cloak || !Give(*p, 38426, 3) || !Give(*p, 52329, 3))
                {
                    Verdict("embroidered=INVALID(spawn or store failed)");
                    return;
                }
                p->learnSpell(75172, false);
                m_player = p->GetObjectGuid();
                m_cloak = cloak->GetObjectGuid();
                Cast(*p, 75172, cloak);
                At(12000, [this]()
                {
                    Player* p = sPlayerRegistry.Find(m_player);
                    Item* cloak = p ? p->GetInventoryMgr().GetItemByGuid(m_cloak) : NULL;
                    if (!cloak)
                    {
                        Verdict("embroidered=INVALID(the player or the cloak was gone)");
                        return;
                    }
                    uint32 const spell = EnchantSpell(*cloak, PERM_ENCHANTMENT_SLOT, ITEM_ENCHANTMENT_TYPE_EQUIP_SPELL);
                    bool const worn = Wear(*p, cloak, EQUIPMENT_SLOT_BACK);
                    Verdict(Judge("embroidered", spell != 0, "equip spell " + Num(spell)) + " | " +
                            Judge("worn", worn && spell && p->Auras().HasAura(spell), "aura " + Num(spell && p->Auras().HasAura(spell))));
                });
            }

        private:
            ObjectGuid m_player;
            ObjectGuid m_cloak;
        };

        /// 4612: an engineer's Synapse Springs on gloves can be used by him, and by no one without Engineering.
        class Tinker : public ClothScenario
        {
        public:
            Tinker() : ClothScenario("engineering-tinker-used", 4612) {}

            void Prepare() override
            {
                Player* engineer = Stand(SKILL_ENGINEERING, 525);
                Player* other = Stand(SKILL_ENGINEERING, 0, 2.0f);
                Item* gloves = engineer ? Give(*engineer, 55857) : NULL;
                if (!gloves || !other || !Give(*engineer, 6219) || !Give(*engineer, 52326, 2) ||
                    !Give(*engineer, 67749))
                {
                    Verdict("applied=INVALID(spawn or store failed)");
                    return;
                }
                engineer->learnSpell(82175, false);
                m_engineer = engineer->GetObjectGuid();
                m_other = other->GetObjectGuid();
                m_gloves = gloves->GetObjectGuid();
                Cast(*engineer, 82175, gloves);
                At(12000, [this]() { Used(); });
            }

        private:
            void Used()
            {
                Player* engineer = sPlayerRegistry.Find(m_engineer);
                Player* other = sPlayerRegistry.Find(m_other);
                Item* gloves = engineer ? engineer->GetInventoryMgr().GetItemByGuid(m_gloves) : NULL;
                if (!gloves || !other)
                {
                    Verdict("applied=INVALID(a player or the gloves were gone)");
                    return;
                }
                EnchantmentSlot const slot = PERM_ENCHANTMENT_SLOT;    // a tinker's here
                uint32 const enchant = gloves->GetEnchantmentId(slot);
                uint32 const spell = EnchantSpell(*gloves, slot, ITEM_ENCHANTMENT_TYPE_USE_SPELL);
                Item* theirs = Give(*other, 55857);
                if (!spell || !theirs || !Wear(*engineer, gloves, EQUIPMENT_SLOT_HANDS))
                {
                    Verdict(Judge("applied", false, "enchantment " + Num(enchant) + ", use spell " + Num(spell)));
                    return;
                }
                theirs->SetEnchantment(slot, enchant, 0, 0);
                if (!Wear(*other, theirs, EQUIPMENT_SLOT_HANDS))
                {
                    Verdict("applied=INVALID(the other player does not wear the gloves)");
                    return;
                }
                Use(*engineer, gloves, spell);
                Use(*other, theirs, spell);
                bool const mine = engineer->Auras().HasAura(spell) || engineer->HasSpellCooldown(spell);
                bool const none = !other->Auras().HasAura(spell) && !other->HasSpellCooldown(spell);
                Verdict(Judge("applied", true, "enchantment " + Num(enchant)) + " | " +
                        Judge("used", mine, "engineer " + Num(mine)) + " | " +
                        Judge("without", none, "refused " + Num(none)));
            }

            ObjectGuid m_engineer;
            ObjectGuid m_other;
            ObjectGuid m_gloves;
        };

        /// 4613: a specialization's recipe is made by its engineer and refused to the other and, unlearned, to him:
        /// Goblin Rocket Fuel Recipe held, refused to a Gnomish Engineer (who makes the Inlaid Mithril Cylinder
        /// Plans), and made again after switching back.
        class SpecializationRecipes : public SpecializationScenario
        {
        public:
            SpecializationRecipes() : SpecializationScenario("engineering-specialization-recipes", 4613) {}

            void Prepare() override
            {
                Player* p = Stand(SKILL_ENGINEERING, 300);
                if (!p || !Give(*p, 10647, 5) || !Give(*p, 10648, 5))
                {
                    Verdict("held=INVALID(spawn or store failed)");
                    return;
                }
                p->learnSpell(kGoblin, false);
                p->learnSpell(12715, false);
                p->learnSpell(12895, false);
                m_player = p->GetObjectGuid();
                Cast(*p, 12715);
                // each of these crafts takes eight seconds
                At(11000, [this]() { Step(10644, m_held, [](Player& p)
                {
                    p.removeSpell(kGoblin);
                    p.learnSpell(kGnomish, false);
                    Cast(p, 12715);
                }); });
                At(22000, [this]() { Step(10644, m_other, [](Player& p) { Cast(p, 12895); }); });
                At(33000, [this]() { Step(10713, m_own, [](Player& p)
                {
                    ForgetGnomish(p);
                    p.learnSpell(kGoblin, false);
                    Cast(p, 12715);
                }); });
                At(44000, [this]()
                {
                    Step(10644, m_back, [](Player&) {});
                    Player* p = sPlayerRegistry.Find(m_player);
                    Verdict(Judge("held", m_held == 1, "made " + Num(m_held)) + " | " +
                            Judge("notHeld", !m_other && p && p->HasSpell(12715), "made " + Num(m_other)) + " | " +
                            Judge("own", m_own == 1, "made " + Num(m_own)) + " | " +
                            Judge("back", m_back == 1, "made " + Num(m_back)));
                });
            }

        private:
            /// Counts what the last cast made of `item`, takes it away, then does the next thing.
            template<typename Next>
            void Step(uint32 item, uint32& made, Next next)
            {
                if (Player* p = sPlayerRegistry.Find(m_player))
                {
                    made = Held(*p, item);
                    if (made)
                    {
                        p->DestroyItemCount(item, made, true);
                    }
                    next(*p);
                }
            }

            ObjectGuid m_player;
            uint32 m_held = 0, m_other = 0, m_own = 0, m_back = 0;
        };
    }

    void RegisterProfessionClothScenarios(Runner& r)
    {
        r.Register(new CloakAchievements());
        r.Register(new ShamanGoggles());
        r.Register(new LentnerGoggles());
        r.Register(new OneSpecialization());
        r.Register(new SpecializationStaysUnlearned());
        r.Register(new SpecializationQuestLeavesTheLog());
        r.Register(new TeleportersNeedSpecialization());
        r.Register(new TransporterFromGossip());
        r.Register(new RocketRecipes());
        r.Register(new CraftsByCast());
        r.Register(new Embroidery());
        r.Register(new Tinker());
        r.Register(new SpecializationRecipes());
    }
}
