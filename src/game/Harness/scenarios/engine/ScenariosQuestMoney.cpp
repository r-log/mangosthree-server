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
 * @file ScenariosQuestMoney.cpp
 * @brief The money of a quest that follows the player's level (4795): shown in the reward window and paid.
 */

#include "Harness/Scenario.h"
#include "Harness/Harness.h"
#include "data/hooks/GameConfig.h"
#include "data/world/ObjectMgr.h"
#include "data/world/QuestDef.h"
#include "entities/object/GossipDef.h"
#include "entities/player/Player.h"
#include "session/WorldSession.h"
#include "Opcodes.h"
#include "WorldPacket.h"

#include <string>

namespace Harness
{
    namespace
    {
        const Pt QM = { -3122.6f, -261.3f, 46.0f };

        uint32 const kBasicOrders = 25199;                  ///< level -1, share 1 of the money table
        uint32 const kFireworks = 24848;                    ///< level -1, share 1, no money in place of experience
        uint32 const kBenefactor = 11549;                   ///< costs 1000 gold

        /// 4795: a quest of the player's level pays and shows the table's money at 12 and at 56, and one with no
        /// money in place of experience does at 85, where the window shows it too. A quest that costs money shows its
        /// cost at 85.
        class QuestMoneyByLevel : public Scenario
        {
        public:
            QuestMoneyByLevel() : Scenario("quest-money-by-level", 4795) {}
            bool UsesPlayer() const override { return true; }

            void Prepare() override
            {
                Verdict(Check("level12", 12, kBasicOrders, 500, 0.0f) + " | " +
                        Check("level56", 56, kBasicOrders, 8500, 2.0f) + " | " +
                        Check("level85", 85, kFireworks, 9400, 4.0f) + " | " + Cost(6.0f));
            }

        private:
            std::string Check(char const* name, uint32 level, uint32 questId, uint32 amount, float off)
            {
                Player* p = SpawnPlayer(QM.x, QM.y + off, Ground(QM.x, QM.y + off, QM.z), 0.0f);
                StagePlan plan;
                plan.level = level;
                Quest const* quest = sObjectMgr.GetQuestTemplate(questId);
                if (!p || !quest || !StagePlayer(*p, plan) || quest->GetQuestLevel() != -1)
                {
                    return std::string(name) + "=INVALID(no player, or the quest is not as expected)";
                }

                uint32 const want = uint32(amount * sGameConfig.getConfig(CONFIG_FLOAT_RATE_DROP_MONEY));
                Show(*p, *quest);

                uint64 const before = p->GetMoney();
                p->RewardQuest(quest, 0, p, false);
                uint64 const paid = p->GetMoney() - before;

                return std::string(name) + (m_shown == want && paid == want ? "=OK(" : "=BUG(") + "shown " +
                       std::to_string(m_shown) + ", paid " + std::to_string(paid) + ", table " + std::to_string(want) + ")";
            }

            std::string Cost(float off)
            {
                Player* p = SpawnPlayer(QM.x, QM.y + off, Ground(QM.x, QM.y + off, QM.z), 0.0f);
                StagePlan plan;
                plan.level = 85;
                Quest const* quest = sObjectMgr.GetQuestTemplate(kBenefactor);
                if (!p || !quest || !StagePlayer(*p, plan) || quest->GetRewOrReqMoneyNoLevel() >= 0)
                {
                    return "cost=INVALID(no player, or the quest is not as expected)";
                }
                Show(*p, *quest);
                return std::string("cost") + (int32(m_shown) == quest->GetRewOrReqMoneyNoLevel() ? "=OK(" : "=BUG(") +
                       "shown " + std::to_string(int32(m_shown)) + ")";
            }

            void Show(Player& p, Quest const& quest)
            {
                m_shown = 0;
                SessionOf(p)->SetSocketlessSink(&QuestMoneyByLevel::Heard, this);
                p.PlayerTalkClass->SendQuestGiverOfferReward(&quest, p.GetObjectGuid(), true);
                SessionOf(p)->SetSocketlessSink(NULL, NULL);
            }

            static void Heard(void* context, WorldPacket const& packet)
            {
                if (packet.GetOpcode() != SMSG_QUESTGIVER_OFFER_REWARD)
                {
                    return;
                }
                WorldPacket copy(packet);
                ObjectGuid guid;
                std::string text;
                uint8 autoFinish = 0;
                uint32 value = 0, emotes = 0;
                copy >> guid >> value;                                          // quest
                for (uint32 i = 0; i < 6; ++i)
                {
                    copy >> text;                                               // title, reward text and the portraits' four
                }
                copy >> value >> value >> autoFinish >> value >> value >> emotes;
                for (uint32 i = 0; i < emotes * 2; ++i)
                {
                    copy >> value;
                }
                // the choices' count, ids, counts and displays, then the same of the rewards
                for (uint32 i = 0; i < 1 + 3 * QUEST_REWARD_CHOICES_COUNT + 1 + 3 * QUEST_REWARDS_COUNT; ++i)
                {
                    copy >> value;
                }
                copy >> static_cast<QuestMoneyByLevel*>(context)->m_shown;
            }

            uint32 m_shown = 0;
        };
    }

    void RegisterQuestMoneyScenarios(Runner& r)
    {
        r.Register(new QuestMoneyByLevel());
    }
}
