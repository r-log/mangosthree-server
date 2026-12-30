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
 * @file ScenariosDailyRotation.cpp
 * @brief The daily quests that take turns (4460 to 4465): one a day from each giver, the change at the reset, a quest
 *        held over, a reload, one a day across a side's cities, and Jewelcrafting's 475.
 *
 * The quests are accepted and handed in with the client's packets. The day is set on the rotation itself, as the daily
 * reset sets it, and put back before the scenario ends.
 */

#include "Harness/Scenario.h"
#include "Harness/Harness.h"
#include "data/world/DailyQuestRotation.h"
#include "data/world/ObjectMgr.h"
#include "data/world/QuestDef.h"
#include "entities/creature/Creature.h"
#include "entities/object/GossipDef.h"
#include "entities/player/Player.h"
#include "entities/player/inventory/InventoryMgr.h"
#include "entities/player/quests/QuestStatusMgr.h"
#include "session/OpcodeTable.h"
#include "session/WorldSession.h"
#include "Opcodes.h"
#include "WorldPacket.h"

#include <string>
#include <vector>

namespace Harness
{
    namespace
    {
        const Pt DQ = { -3122.6f, -261.3f, 46.0f };

        uint32 const kRobbyFlay = 42288;        // Stormwind's cooking dailies
        uint32 const kDaryl = 5159;             // Ironforge's
        uint32 const kIsabel = 50480;           // Stormwind's jewelcrafting dailies
        uint32 const kKingsCider = 26183;       // one of Flay's five
        uint32 const kFeelingCrabby = 26177;    // another
        std::vector<uint32> const kFlayQuests = { 26153, 26177, 26183, 26190, 26192 };
        std::vector<uint32> const kDarylQuests = { 29351, 29352, 29353, 29355, 29356 };
        std::vector<uint32> const kIsabelQuests = { 25105, 25154, 25155, 25156, 25157 };

        std::string Num(uint32 v)
        {
            return std::to_string(v);
        }

        std::string Judge(char const* name, bool ok, std::string const& seen)
        {
            return std::string(name) + (ok ? "=OK(" : "=BUG(") + seen + ")";
        }

        /// The rotation's day, put back when the scenario leaves.
        struct DayKept
        {
            uint32 const day = sDailyQuestRotation.Day();
            ~DayKept() { sDailyQuestRotation.SetDay(day); }
        };

        /// Sets the first day from today on which `quest` is offered; false when no day offers it.
        bool SetDayOffering(uint32 quest)
        {
            uint32 const from = sDailyQuestRotation.Day();
            for (uint32 day = from; day < from + 500; ++day)
            {
                sDailyQuestRotation.SetDay(day);
                if (sDailyQuestRotation.IsOffered(quest))
                {
                    return true;
                }
            }
            return false;
        }

        /// A level 85 human with 525 in the skill, the givers beside him.
        class DailyScenario : public Scenario
        {
        public:
            DailyScenario(char const* name, int order) : Scenario(name, order) {}
            bool UsesPlayer() const override { return true; }

            void Prepare() override
            {
                DayKept const kept;
                m_p = SpawnPlayer(DQ.x, DQ.y, Ground(DQ.x, DQ.y, DQ.z), 0.0f);
                StagePlan plan;
                plan.level = 85;
                if (!m_p || !StagePlayer(*m_p, plan))
                {
                    Verdict("refused=INVALID(the player could not be staged)");
                    return;
                }
                m_p->SetSkill(SKILL_COOKING, 525, 525);
                Run(*m_p);
            }

        protected:
            virtual void Run(Player& p) = 0;

            Creature* Giver(uint32 entry, float aside = 0.0f)
            {
                return Spawn(entry, DQ.x + 2.0f, DQ.y + aside, Ground(DQ.x + 2.0f, DQ.y + aside, DQ.z), 3.14f);
            }

            /// The quests of `quests` the giver's menu offers.
            static std::vector<uint32> Offered(Player& p, Creature& giver, std::vector<uint32> const& quests)
            {
                p.PrepareQuestMenu(giver.GetObjectGuid());
                QuestMenu& menu = p.PlayerTalkClass->GetQuestMenu();
                std::vector<uint32> offered;
                for (uint32 quest : quests)
                {
                    if (menu.HasItem(quest))
                    {
                        offered.push_back(quest);
                    }
                }
                return offered;
            }

            static std::string List(std::vector<uint32> const& quests)
            {
                std::string out;
                for (uint32 quest : quests)
                {
                    out += (out.empty() ? "" : "+") + Num(quest);
                }
                return out.empty() ? "none" : out;
            }

            /// CMSG_QUESTGIVER_ACCEPT_QUEST; true when the quest is then in the log.
            static bool Accept(Player& p, Creature& giver, uint32 quest)
            {
                WorldPacket packet(CMSG_QUESTGIVER_ACCEPT_QUEST, 8 + 4 + 4);
                packet << giver.GetObjectGuid() << uint32(quest) << uint32(0);
                opcodeTable[CMSG_QUESTGIVER_ACCEPT_QUEST].handler(*SessionOf(p), packet);
                return InLog(p, quest);
            }

            static bool InLog(Player& p, uint32 quest)
            {
                return p.FindQuestSlot(quest) < MAX_QUEST_LOG_SIZE;
            }

            Player* m_p = NULL;
        };

        /// 4460: the giver offers one of its five and no other can be started.
        class DailyOffer : public DailyScenario
        {
        public:
            DailyOffer() : DailyScenario("engine-daily-rotation-offer", 4460) {}

        protected:
            void Run(Player& p) override
            {
                Creature* flay = Giver(kRobbyFlay);
                if (!flay || !SetDayOffering(kKingsCider))
                {
                    Verdict("offer=INVALID(no giver, or no day offers the quest)");
                    return;
                }
                std::vector<uint32> const offered = Offered(p, *flay, kFlayQuests);
                bool const other = Accept(p, *flay, kFeelingCrabby);
                bool const today = Accept(p, *flay, kKingsCider);
                Verdict(Judge("offer", offered.size() == 1 && offered[0] == kKingsCider && !other && today,
                              "offered " + List(offered) + ", another accepted " + Num(other) + ", today's accepted " +
                              Num(today)));
            }
        };

        /// 4461: the next day's quest takes the place of the last one.
        class DailyReset : public DailyScenario
        {
        public:
            DailyReset() : DailyScenario("engine-daily-rotation-reset", 4461) {}

        protected:
            void Run(Player& p) override
            {
                Creature* flay = Giver(kRobbyFlay);
                if (!flay || !SetDayOffering(kKingsCider))
                {
                    Verdict("reset=INVALID(no giver, or no day offers the quest)");
                    return;
                }
                std::vector<uint32> const before = Offered(p, *flay, kFlayQuests);
                if (!SetDayOffering(kFeelingCrabby))
                {
                    Verdict("reset=INVALID(no day offers the second quest)");
                    return;
                }
                std::vector<uint32> const after = Offered(p, *flay, kFlayQuests);
                bool const old = Accept(p, *flay, kKingsCider);
                Verdict(Judge("reset", before == std::vector<uint32>{ kKingsCider } &&
                              after == std::vector<uint32>{ kFeelingCrabby } && !old,
                              "before " + List(before) + ", after " + List(after) + ", the old one accepted " + Num(old)));
            }
        };

        /// 4462: a quest held over is handed in on a later day, and that day's quest is then not given.
        class DailyHeldOver : public DailyScenario
        {
        public:
            DailyHeldOver() : DailyScenario("engine-daily-rotation-held-over", 4462) {}

        protected:
            void Run(Player& p) override
            {
                Creature* flay = Giver(kRobbyFlay);
                Quest const* quest = sObjectMgr.GetQuestTemplate(kKingsCider);
                if (!flay || !quest || !SetDayOffering(kKingsCider) || !Accept(p, *flay, kKingsCider) ||
                    !SetDayOffering(kFeelingCrabby))
                {
                    Verdict("handin=INVALID(the first day's quest was not held)");
                    return;
                }
                std::vector<uint32> const holding = Offered(p, *flay, { kFeelingCrabby });
                for (int i = 0; i < QUEST_ITEM_OBJECTIVES_COUNT; ++i)
                {
                    ItemPosCountVec dest;
                    if (quest->ReqItemId[i] && p.CanStoreNewItem(NULL_BAG, NULL_SLOT, dest, quest->ReqItemId[i],
                                                                 quest->ReqItemCount[i]) == EQUIP_ERR_OK)
                    {
                        p.StoreNewItem(dest, quest->ReqItemId[i], true);
                    }
                }
                p.CompleteQuest(kKingsCider);

                WorldPacket packet(CMSG_QUESTGIVER_CHOOSE_REWARD, 8 + 4 + 4);
                packet << flay->GetObjectGuid() << uint32(kKingsCider) << uint32(0);
                opcodeTable[CMSG_QUESTGIVER_CHOOSE_REWARD].handler(*SessionOf(p), packet);

                bool const handedIn = !InLog(p, kKingsCider) && !p.SatisfyQuestDay(quest, false);
                std::vector<uint32> const done = Offered(p, *flay, kFlayQuests);
                bool const second = Accept(p, *flay, kFeelingCrabby);
                Verdict(Judge("handin", holding.empty() && handedIn && done.empty() && !second,
                              "today's offered while holding " + List(holding) + ", handed in " + Num(handedIn) +
                              ", offered after " + List(done) + ", a second one accepted " + Num(second)));
            }
        };

        /// 4463: the rotations read again on the same day offer the same quests.
        class DailyReload : public DailyScenario
        {
        public:
            DailyReload() : DailyScenario("engine-daily-rotation-reload", 4463) {}

        protected:
            void Run(Player& p) override
            {
                Creature* flay = Giver(kRobbyFlay);
                Creature* daryl = Giver(kDaryl, 2.0f);
                if (!flay || !daryl)
                {
                    Verdict("reload=INVALID(no giver)");
                    return;
                }
                std::vector<uint32> const first = Offered(p, *flay, kFlayQuests);
                std::vector<uint32> const second = Offered(p, *daryl, kDarylQuests);
                sDailyQuestRotation.LoadFromDB();
                std::vector<uint32> const firstAgain = Offered(p, *flay, kFlayQuests);
                std::vector<uint32> const secondAgain = Offered(p, *daryl, kDarylQuests);
                Verdict(Judge("reload", first.size() == 1 && second.size() == 1 && first == firstAgain &&
                              second == secondAgain, "offered " + List(first) + " and " + List(second) +
                              ", after the reload " + List(firstAgain) + " and " + List(secondAgain)));
            }
        };

        /// 4464: a side's cities have their own pick, and one of them a day is all a player takes.
        class DailyOneCity : public DailyScenario
        {
        public:
            DailyOneCity() : DailyScenario("engine-daily-rotation-one-city", 4464) {}

        protected:
            void Run(Player& p) override
            {
                Creature* flay = Giver(kRobbyFlay);
                Creature* daryl = Giver(kDaryl, 2.0f);
                if (!flay || !daryl || !SetDayOffering(kKingsCider))
                {
                    Verdict("city=INVALID(no giver, or no day offers the quest)");
                    return;
                }
                std::vector<uint32> const before = Offered(p, *daryl, kDarylQuests);
                bool const taken = Accept(p, *flay, kKingsCider);
                std::vector<uint32> const after = Offered(p, *daryl, kDarylQuests);
                Verdict(Judge("city", before.size() == 1 && taken && after.empty(),
                              "Ironforge offered " + List(before) + ", Stormwind's taken " + Num(taken) +
                              ", Ironforge then " + List(after)));
            }
        };

        /// 4465: the jewelcrafting dailies are given from 475.
        class DailyJewelcrafting : public DailyScenario
        {
        public:
            DailyJewelcrafting() : DailyScenario("engine-daily-rotation-jewelcrafting", 4465) {}

        protected:
            void Run(Player& p) override
            {
                Creature* isabel = Giver(kIsabel);
                if (!isabel)
                {
                    Verdict("jewelcrafting=INVALID(no giver)");
                    return;
                }
                p.SetSkill(SKILL_JEWELCRAFTING, 474, 525);
                std::vector<uint32> const low = Offered(p, *isabel, kIsabelQuests);
                p.SetSkill(SKILL_JEWELCRAFTING, 475, 525);
                std::vector<uint32> const high = Offered(p, *isabel, kIsabelQuests);
                Verdict(Judge("jewelcrafting", low.empty() && high.size() == 1,
                              "at 474 " + List(low) + ", at 475 " + List(high)));
            }
        };
    }

    void RegisterDailyRotationScenarios(Runner& r)
    {
        r.Register(new DailyOffer());
        r.Register(new DailyReset());
        r.Register(new DailyHeldOver());
        r.Register(new DailyReload());
        r.Register(new DailyOneCity());
        r.Register(new DailyJewelcrafting());
    }
}
