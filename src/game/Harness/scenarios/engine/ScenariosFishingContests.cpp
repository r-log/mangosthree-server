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
 * @file ScenariosFishingContests.cpp
 * @brief The weekly fishing contests (4780 to 4784): the first hand-in wins and the next player gets the consolation,
 *        the winner stays after the winners are read again, the next event opens the quests, the Extravaganza is won
 *        once too, and the winner is yelled.
 *
 * The quests are handed in with the client's packet. The contests' game events are started for the scenario and left
 * as they were before it ends; stopping one forgets its winner.
 */

#include "Harness/Scenario.h"
#include "Harness/Harness.h"
#include "app/GameEventScheduler.h"
#include "data/world/GameEventMgr.h"
#include "data/world/QuestContests.h"
#include "data/world/QuestDef.h"
#include "entities/creature/Creature.h"
#include "entities/object/GossipDef.h"
#include "entities/player/Player.h"
#include "entities/player/inventory/InventoryMgr.h"
#include "persistence/characters/quests/QuestContestRepository.h"
#include "persistence/world/events/GameEventDataRepository.h"
#include "persistence/world/quests/QuestDataRepository.h"
#include "session/OpcodeTable.h"
#include "session/WorldSession.h"
#include "Opcodes.h"
#include "WorldPacket.h"

#include <chrono>
#include <string>
#include <thread>

namespace Harness
{
    namespace
    {
        const Pt FC = { -3122.6f, -261.3f, 46.0f };

        uint32 const kElder = 38294;            // Elder Clearwater
        uint32 const kRiggle = 15077;           // Riggle Bassbait
        uint32 const kDerby = 24803;            // Kalu'ak Fishing Derby
        uint32 const kConsolation = 24806;      // Better Luck Next Time
        uint32 const kAngler = 8193;            // Master Angler
        uint32 const kShark = 50289;            // Blacktip Shark
        uint32 const kTastyfish = 19807;        // Speckled Tastyfish
        uint32 const kBag = 46007;              // Bag of Fishing Treasures
        uint32 const kRing = 50255;             // Dread Pirate Ring
        uint32 const kPole = 19970;             // Arcanite Fishing Pole
        uint16 const kDerbyEvent = 82;
        uint16 const kAnglerEvent = 81;

        std::string Num(uint32 v)
        {
            return std::to_string(v);
        }

        std::string Judge(char const* name, bool ok, std::string const& seen)
        {
            return std::string(name) + (ok ? "=OK(" : "=BUG(") + seen + ")";
        }

        /// The event running anew, its winners forgotten; left as it was found.
        struct EventKept
        {
            uint16 const event;
            bool const active;

            explicit EventKept(uint16 id) : event(id), active(sGameEventMgr.IsActiveEvent(id))
            {
                Renew();
            }

            ~EventKept()
            {
                sGameEventScheduler.StopEvent(event);
                if (active)
                {
                    sGameEventScheduler.StartEvent(event);
                }
            }

            /// Stops the event and starts it: the next week's. One that does not run may still have a stored winner.
            void Renew() const
            {
                if (sGameEventMgr.IsActiveEvent(event))
                {
                    sGameEventScheduler.StopEvent(event);
                }
                else
                {
                    sQuestContests.OnEventStop(event);
                }
                sGameEventScheduler.StartEvent(event);
            }
        };

        /// Waits until the winner of `quest` stands in the database: he is stored with the queue, not at once.
        void AwaitStored(uint32 quest, Player const& winner)
        {
            for (int i = 0; i < 200; ++i)
            {
                for (QuestContestWinnerRow const& row : QuestContestRepository::QueryWinners())
                {
                    if (row.quest == quest && row.guid == winner.GetGUIDLow())
                    {
                        return;
                    }
                }
                std::this_thread::sleep_for(std::chrono::milliseconds(20));
            }
        }

        /// Two level 85 fishermen with their catch beside the contest's giver.
        class ContestScenario : public Scenario
        {
        public:
            ContestScenario(char const* name, int order, uint16 event, uint32 giver, uint32 fish, uint32 count) :
                Scenario(name, order), m_event(event), m_giverEntry(giver), m_fish(fish), m_count(count) {}
            bool UsesPlayer() const override { return true; }

            void Prepare() override
            {
                if (!sGameEventMgr.IsValidEvent(m_event))
                {
                    Verdict("contest=BUG(no game event of the contest)");
                    return;
                }
                EventKept const kept(m_event);
                Player* first = Fisher(0.0f);
                Player* second = Fisher(1.5f);
                Creature* giver = Spawn(m_giverEntry, FC.x + 2.0f, FC.y, Ground(FC.x + 2.0f, FC.y, FC.z), 3.14f);
                if (!first || !second || !giver)
                {
                    Verdict("contest=INVALID(the players or the giver could not be staged)");
                    return;
                }
                Run(*first, *second, *giver, kept);
            }

        protected:
            virtual void Run(Player& first, Player& second, Creature& giver, EventKept const& kept) = 0;

            Player* Fisher(float aside)
            {
                Player* p = SpawnPlayer(FC.x, FC.y + aside, Ground(FC.x, FC.y + aside, FC.z), 0.0f);
                StagePlan plan;
                plan.level = 85;
                if (!p || !StagePlayer(*p, plan))
                {
                    return NULL;
                }
                p->SetSkill(SKILL_FISHING, 525, 525);
                ItemPosCountVec dest;
                if (p->CanStoreNewItem(NULL_BAG, NULL_SLOT, dest, m_fish, m_count) != EQUIP_ERR_OK)
                {
                    return NULL;
                }
                p->StoreNewItem(dest, m_fish, true);
                return p;
            }

            static bool Offered(Player& p, Creature& giver, uint32 quest)
            {
                p.PrepareQuestMenu(giver.GetObjectGuid());
                return p.PlayerTalkClass->GetQuestMenu().HasItem(quest);
            }

            /// CMSG_QUESTGIVER_CHOOSE_REWARD, the first choice.
            static void HandIn(Player& p, Creature& giver, uint32 quest)
            {
                WorldPacket packet(CMSG_QUESTGIVER_CHOOSE_REWARD, 8 + 4 + 4);
                packet << giver.GetObjectGuid() << uint32(quest) << uint32(0);
                opcodeTable[CMSG_QUESTGIVER_CHOOSE_REWARD].handler(*SessionOf(p), packet);
            }

            static uint32 Has(Player& p, uint32 item)
            {
                return p.GetInventoryMgr().GetItemCount(item, false);
            }

            uint16 const m_event;
            uint32 const m_giverEntry;
            uint32 const m_fish;
            uint32 const m_count;
        };

        class DerbyScenario : public ContestScenario
        {
        public:
            DerbyScenario(char const* name, int order) : ContestScenario(name, order, kDerbyEvent, kElder, kShark, 1) {}
        };

        /// 4780: the first shark wins the grand prize; the second angler is refused it and gets the consolation.
        class DerbyTwoHandIns : public DerbyScenario
        {
        public:
            DerbyTwoHandIns() : DerbyScenario("engine-fishing-derby-two-hand-ins", 4780) {}

        protected:
            void Run(Player& first, Player& second, Creature& elder, EventKept const&) override
            {
                bool const early = Offered(second, elder, kConsolation);
                HandIn(first, elder, kDerby);
                bool const prize = Has(first, kRing) == 1 && Has(first, kShark) == 0;
                bool const closed = !Offered(second, elder, kDerby);
                HandIn(second, elder, kDerby);
                bool const refused = Has(second, kRing) == 0 && Has(second, kShark) == 1;
                bool const open = Offered(second, elder, kConsolation);
                HandIn(second, elder, kConsolation);
                bool const consoled = Has(second, kBag) == 1 && Has(second, kShark) == 0;
                Verdict(Judge("derby", !early && prize && closed && refused && open && consoled,
                              "consolation before a winner " + Num(early) + ", first won " + Num(prize) +
                              ", prize closed " + Num(closed) + ", second refused " + Num(refused) +
                              ", consolation open " + Num(open) + " and given " + Num(consoled)));
            }
        };

        /// 4781: the winners read again, as after a restart within the event, keep the prize closed.
        class DerbyReload : public DerbyScenario
        {
        public:
            DerbyReload() : DerbyScenario("engine-fishing-derby-reload", 4781) {}

        protected:
            void Run(Player& first, Player& second, Creature& elder, EventKept const&) override
            {
                HandIn(first, elder, kDerby);
                AwaitStored(kDerby, first);
                sQuestContests.LoadFromDB();
                bool const closed = !Offered(second, elder, kDerby);
                HandIn(second, elder, kDerby);
                bool const refused = Has(second, kRing) == 0 && Has(second, kShark) == 1;
                bool const open = Offered(second, elder, kConsolation);
                Verdict(Judge("reload", Has(first, kRing) == 1 && closed && refused && open,
                              "first won " + Num(Has(first, kRing)) + ", after the reload prize closed " + Num(closed) +
                              ", second refused " + Num(refused) + ", consolation open " + Num(open)));
            }
        };

        /// 4782: the next event opens the prize again, to last week's winner too, and closes the consolation.
        class DerbyNextEvent : public DerbyScenario
        {
        public:
            DerbyNextEvent() : DerbyScenario("engine-fishing-derby-next-event", 4782) {}

        protected:
            void Run(Player& first, Player& second, Creature& elder, EventKept const& kept) override
            {
                HandIn(first, elder, kDerby);
                bool const won = Has(first, kRing) == 1 && !Offered(second, elder, kDerby);
                kept.Renew();
                bool const open = Offered(second, elder, kDerby) && Offered(first, elder, kDerby);
                bool const shut = !Offered(second, elder, kConsolation);
                HandIn(second, elder, kDerby);
                Verdict(Judge("next", won && open && shut && Has(second, kRing) == 1,
                              "won " + Num(won) + ", open in the next event " + Num(open) + ", consolation shut " +
                              Num(shut) + ", second then won " + Num(Has(second, kRing))));
            }
        };

        /// 4783: the first forty tastyfish win the Extravaganza; the next angler keeps his.
        class AnglerTwoHandIns : public ContestScenario
        {
        public:
            AnglerTwoHandIns() : ContestScenario("engine-fishing-extravaganza-one-winner", 4783, kAnglerEvent, kRiggle,
                                                 kTastyfish, 40) {}

        protected:
            void Run(Player& first, Player& second, Creature& riggle, EventKept const&) override
            {
                HandIn(first, riggle, kAngler);
                bool const won = Has(first, kPole) == 1 && Has(first, kTastyfish) == 0;
                AwaitStored(kAngler, first);
                sQuestContests.LoadFromDB();
                bool const closed = !Offered(second, riggle, kAngler);
                HandIn(second, riggle, kAngler);
                bool const refused = Has(second, kPole) == 0 && Has(second, kTastyfish) == 40;
                Verdict(Judge("angler", won && closed && refused,
                              "first won " + Num(won) + ", closed " + Num(closed) + ", second refused " + Num(refused)));
            }
        };

        /// 4784: the winner is yelled to those who hear the Elder, the second hand-in is not. The harness map stands in
        /// for Northrend.
        class DerbyWinnerYell : public DerbyScenario
        {
        public:
            DerbyWinnerYell() : DerbyScenario("engine-fishing-derby-winner-yell", 4784) {}

        protected:
            void Run(Player& first, Player& second, Creature& elder, EventKept const&) override
            {
                GameEventYellRow yell;
                yell.event = kDerbyEvent;
                yell.moment = EVENT_YELL_CONTEST_WON;
                yell.speaker = kElder;
                yell.text = 1862;
                yell.map = second.GetMapId();
                sQuestContests.Load(QuestDataRepository::QueryContests(), { yell });

                m_heard = 0;
                SessionOf(second)->SetSocketlessSink(&DerbyWinnerYell::Heard, this);
                HandIn(first, elder, kDerby);
                uint32 const atWin = m_heard;
                HandIn(second, elder, kDerby);
                SessionOf(second)->SetSocketlessSink(NULL, NULL);
                AwaitStored(kDerby, first);         // or the winner is not read here and stays behind in the database
                sQuestContests.LoadFromDB();

                Verdict(Judge("yell", atWin == 1 && m_heard == 1,
                              "yells at the win " + Num(atWin) + ", after the second hand-in " + Num(m_heard)));
            }

        private:
            static void Heard(void* context, WorldPacket const& packet)
            {
                if (packet.GetOpcode() != SMSG_MESSAGECHAT)
                {
                    return;
                }
                std::string const bytes(reinterpret_cast<char const*>(packet.contents()), packet.size());
                if (bytes.find("has won the Kalu'ak Fishing Derby!") != std::string::npos)
                {
                    ++static_cast<DerbyWinnerYell*>(context)->m_heard;
                }
            }

            uint32 m_heard = 0;
        };
    }

    void RegisterFishingContestsScenarios(Runner& r)
    {
        r.Register(new DerbyTwoHandIns());
        r.Register(new DerbyReload());
        r.Register(new DerbyNextEvent());
        r.Register(new AnglerTwoHandIns());
        r.Register(new DerbyWinnerYell());
    }
}
