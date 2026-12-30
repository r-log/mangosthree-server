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
 * @file ScenariosEchoIsles.cpp
 * @brief The troll starting quests of the Echo Isles that the world rows and echo_isles.cpp script, orders 4600 to 4611,
 * each at its own place. The harness map carries none of the world's spawns, so a scenario puts the actors there itself.
 */

#include "Harness/Scenario.h"
#include "Harness/Harness.h"
#include "ai/CreatureAI.h"
#include "data/dbc/DBCStores.h"
#include "data/world/ObjectMgr.h"
#include "entities/creature/Creature.h"
#include "entities/creature/Vehicle.h"
#include "entities/gameobject/GameObject.h"
#include "entities/object/GossipDef.h"
#include "entities/player/Player.h"
#include "entities/player/quests/QuestStatusMgr.h"
#include "entities/unit/UnitCombat.h"
#include "maps/GridMap.h"
#include "maps/Map.h"
#include "session/OpcodeTable.h"
#include "session/WorldSession.h"
#include "Opcodes.h"
#include "WorldPacket.h"

#include <cmath>
#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace Harness
{
    namespace
    {
        uint32 const kTrollFaction = 116;

        /// An actor of the world and where its row puts it.
        struct Stand
        {
            uint32 entry;
            float x, y, z, o;
        };

        Stand const kTortunga = { 38440, -1313.46f, -5609.68f, 23.8f, 1.38f };
        Stand const kMorakki = { 38442, -1267.67f, -5548.39f, 20.7f, 0.48f };
        Stand const kJornun = { 38989, -1330.82f, -5558.85f, 21.5f, 0.24f };
        Stand const kZuni = { 38931, -1327.42f, -5557.94f, 21.5f, 2.59f };
        Stand const kSwiftclaw = { 37989, -1609.99f, -5362.79f, 3.8f, 0.9f };

        std::string Num(uint32 v)
        {
            return std::to_string(v);
        }

        std::string Judge(char const* name, bool ok, std::string const& seen)
        {
            return std::string(name) + (ok ? "=OK(" : "=BUG(") + seen + ")";
        }

        float Yards(WorldObject const& who, float x, float y)
        {
            float const dx = who.Where().X() - x;
            float const dy = who.Where().Y() - y;
            return std::sqrt(dx * dx + dy * dy);
        }

        /// A low level player of the trolls' faction at a place on the isles.
        class EchoScenario : public Scenario
        {
        public:
            EchoScenario(char const* name, int order) : Scenario(name, order) {}
            bool UsesPlayer() const override { return true; }

        protected:
            Player* Troll(float x, float y, float z, uint8 classId = CLASS_WARRIOR)
            {
                Load(x, y);
                Player* p = SpawnPlayer(x, y, Ground(x, y, z), 0.0f, classId);
                StagePlan plan;
                plan.level = 5;
                if (!p || !StagePlayer(*p, plan))
                {
                    return NULL;
                }
                p->setFaction(kTrollFaction);
                m_pg = p->GetObjectGuid();
                return p;
            }

            Player* P() const { return GetMap()->GetPlayer(m_pg); }

            Creature* Put(Stand const& at) { return Spawn(at.entry, at.x, at.y, Ground(at.x, at.y, at.z), at.o); }

            static bool Take(Player& p, uint32 quest)
            {
                Quest const* q = sObjectMgr.GetQuestTemplate(quest);
                if (!q)
                {
                    return false;
                }
                p.AddQuest(q, NULL);
                return p.FindQuestSlot(quest) < MAX_QUEST_LOG_SIZE;
            }

            /// The quest handed in: its row alone, then the area spells as the reward looks at them.
            static void HandIn(Player& p, uint32 quest)
            {
                p.SetQuestStatus(quest, QUEST_STATUS_COMPLETE);
                p.GetQuestStatusMgr().MarkRewarded(quest);
                LookAround(p);
            }

            /// What entering the area does for the player.
            static void LookAround(Player& p)
            {
                uint32 zone = 0;
                uint32 area = 0;
                p.GetTerrain()->GetZoneAndAreaId(zone, area, p.Where().X(), p.Where().Y(), p.Where().Z());
                p.UpdateZone(zone, area);
            }

            static bool Sees(Player& p, Creature* c)
            {
                return c && c->IsVisibleForInState(&p, &p, false);
            }

            static void Hello(Player& p, Creature& npc)
            {
                WorldPacket packet(CMSG_GOSSIP_HELLO, 8);
                packet << npc.GetObjectGuid();
                opcodeTable[CMSG_GOSSIP_HELLO].handler(*SessionOf(p), packet);
            }

            static uint32 Options(Player& p)
            {
                return p.PlayerTalkClass->GetGossipMenu().MenuItemCount();
            }

            static void Select(Player& p, Creature& npc, uint32 option)
            {
                WorldPacket packet(CMSG_GOSSIP_SELECT_OPTION, 8 + 4 + 4);
                packet << npc.GetObjectGuid() << uint32(p.PlayerTalkClass->GetGossipMenu().GetMenuId()) << uint32(option);
                opcodeTable[CMSG_GOSSIP_SELECT_OPTION].handler(*SessionOf(p), packet);
            }

            ObjectGuid m_pg;
        };

        /// 4600: Young and Vicious handed in, the givers and the helpers of the next quest stand in the Hold.
        class EchoNextGivers : public EchoScenario
        {
        public:
            EchoNextGivers() : EchoScenario("echo-next-quest-givers", 4600) {}

            void Prepare() override
            {
                Player* p = Troll(-1300.0f, -5580.0f, 22.0f, CLASS_ROGUE);     // an orc: the quest is the Horde's
                if (!p)
                {
                    Verdict("givers=INVALID(no player)");
                    return;
                }
                m_who[0] = Put(kTortunga);
                m_who[1] = Put(kMorakki);
                m_who[2] = Put(kJornun);
                m_who[3] = Put(kZuni);
                for (int i : { 0, 1 })
                {
                    if (m_who[i])
                    {
                        m_who[i]->CastSpell(m_who[i], 65017, true);         // what their spawns wear in the Hold
                    }
                }
                LookAround(*p);
                std::string const before = Seen(*p);
                HandIn(*p, 24626);
                std::string const next = Seen(*p);
                bool offered = false;
                if (m_who[0])
                {
                    p->PrepareQuestMenu(m_who[0]->GetObjectGuid());
                    offered = p->PlayerTalkClass->GetQuestMenu().HasItem(25035);
                }
                HandIn(*p, 25035);
                std::string const after = Seen(*p);
                Verdict(Judge("givers", before == "0000" && next == "1111" && after == "1110" && offered,
                              "Tortunga, Morakki, Jornun, Zuni: before " + before + ", next " + next + ", after " + after +
                              ", offered " + Num(offered)));
            }

        private:
            std::string Seen(Player& p)
            {
                std::string out;
                for (Creature* who : m_who)
                {
                    out += Sees(p, who) ? "1" : "0";
                }
                return out;
            }

            Creature* m_who[4] = {};
        };

        /// 4601: Swiftclaw is seen on his island by those who are to catch him.
        class EchoSwiftclawSeen : public EchoScenario
        {
        public:
            EchoSwiftclawSeen() : EchoScenario("echo-swiftclaw-seen", 4601) {}

            void Prepare() override
            {
                Player* p = Troll(-1595.0f, -5340.0f, 7.0f);
                if (!p)
                {
                    Verdict("seen=INVALID(no player)");
                    return;
                }
                Creature* swiftclaw = Put(kSwiftclaw);
                LookAround(*p);
                bool const before = Sees(*p, swiftclaw);
                Take(*p, 24626);
                LookAround(*p);
                bool const taken = Sees(*p, swiftclaw);
                HandIn(*p, 24626);
                bool const after = Sees(*p, swiftclaw);
                Verdict(Judge("seen", !before && taken && !after,
                              "before " + Num(before) + ", on the quest " + Num(taken) + ", after " + Num(after)));
            }
        };

        /// 4602: every hit of the class spell on one training target counts, for each class's quest.
        class EchoArtsCount : public EchoScenario
        {
        public:
            EchoArtsCount() : EchoScenario("echo-arts-hits-count", 4602) {}

            void Prepare() override
            {
                Player* p = Troll(-1160.0f, -5475.0f, 12.0f);
                Creature* target = Spawn(38038, -1148.0f, -5475.0f, Ground(-1148.0f, -5475.0f, 12.0f), 3.14f);
                Creature* wounded = Spawn(47057, -1160.0f, -5470.0f, Ground(-1160.0f, -5470.0f, 12.0f), 0.0f);
                if (!p || !target || !wounded)
                {
                    Verdict("arts=INVALID(spawn failed)");
                    return;
                }
                static struct { uint32 quest; uint32 spell; uint32 need; bool heals; } const kArts[] =
                {
                    { 24640, 100, 1, false }, { 26274, 348, 5, false }, { 24778, 56641, 5, false }, { 24752, 5143, 2, false },
                    { 24772, 2098, 3, false }, { 24760, 73899, 3, false }, { 24784, 2061, 5, true }, { 24766, 774, 1, true },
                };
                std::string seen;
                bool ok = true;
                for (auto const& art : kArts)
                {
                    Creature* who = art.heals ? wounded : target;
                    bool const taken = Take(*p, art.quest);
                    SpellEntry const* spell = sSpellStore.LookupEntry(art.spell);
                    for (uint32 i = 0; i < art.need && spell; ++i)
                    {
                        who->AI()->SpellHit(p, spell);
                    }
                    uint32 const count = p->GetReqKillOrCastCurrentCount(art.quest, 44175);
                    ok = ok && taken && count == art.need;
                    seen += (seen.empty() ? "" : ", ") + Num(art.quest) + " " + Num(count) + "/" + Num(art.need);
                }
                Verdict(Judge("arts", ok, seen));
            }
        };

        /// 4603: a tameable beast is not marked as a player's: the client shows its own colour, a crab's is yellow.
        class EchoCrabColour : public EchoScenario
        {
        public:
            EchoCrabColour() : EchoScenario("echo-crab-colour", 4603) {}

            void Prepare() override
            {
                Creature* crab = Spawn(39004, -1160.0f, -5475.0f, Ground(-1160.0f, -5475.0f, 12.0f), 0.0f);
                if (!crab)
                {
                    Verdict("crab=INVALID(spawn failed)");
                    return;
                }
                bool const marked = crab->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_PVP_ATTACKABLE);
                Verdict(Judge("crab", !marked, "player's mark " + Num(marked)));
            }
        };

        struct Pit
        {
            Stand jailor;
            Stand scout;
            Stand cage;
            float x, y, z;
            float standX, standY, standZ;
        };

        Pit const kPits[] =
        {
            { { 39062, -1159.05f, -5529.85f, 11.95f, 0.0f }, { 38142, -1150.28f, -5519.26f, 12.04f, 4.73f },
              { 201968, -1150.21f, -5519.25f, 11.49f, 0.0f }, -1148.5f, -5531.0f, 8.1f, -1160.0f, -5532.5f, 12.0f },
            { { 39062, -1143.19f, -5429.96f, 13.97f, 0.0f }, { 38142, -1135.78f, -5414.38f, 13.39f, 3.48f },
              { 201968, -1135.78f, -5414.38f, 12.85f, 0.0f }, -1147.5f, -5418.5f, 10.6f, -1144.5f, -5432.5f, 13.5f },
        };

        /**
         * 4604, 4605: the challenger speaks to the jailor of a pit, who opens the cage; the scout goes to the middle of
         * the pit and fights the challenger who comes down. 4606: the challenger climbs out in the fight, and the scout
         * is back in its closed cage for the next one.
         */
        class EchoProvingPit : public EchoScenario
        {
        public:
            EchoProvingPit(char const* name, int order, Pit const& pit, bool leaves)
                : EchoScenario(name, order), m_pit(pit), m_leaves(leaves) {}

            void Prepare() override
            {
                Player* p = Troll(m_pit.standX, m_pit.standY, m_pit.standZ);
                Creature* jailor = Put(m_pit.jailor);
                Stand const& in = m_pit.scout;
                Creature* scout = Spawn(in.entry, in.x, in.y, in.z, in.o);      // on the cage's floor, not the ground
                Stand const& at = m_pit.cage;
                GameObject* cage = p ? p->SummonGameObject(at.entry, at.x, at.y, at.z, at.o, 0) : NULL;
                if (!jailor || !scout || !cage || !Take(*p, 24780))
                {
                    Verdict("pit=INVALID(player " + Num(p != NULL) + ", jailor " + Num(jailor != NULL) + ", scout " +
                            Num(scout != NULL) + ", cage " + Num(cage != NULL) + ")");
                    return;
                }
                m_jailor = jailor->GetObjectGuid();
                m_scout = scout->GetObjectGuid();
                m_cage = cage->GetObjectGuid();
                p->SetMaxHealth(5000);
                p->SetHealth(5000);
                At(1000, [this]() { Speak(); });
                At(1500, [this]() { SpeakAgain(); });
                for (uint32 ms = 2000; ms <= 45000; ms += 500)
                {
                    At(ms, [this, ms]() { Watch(ms); });
                }
            }

        private:
            Creature* Jailor() { return Get(m_jailor); }
            Creature* Scout() { return Get(m_scout); }

            bool CageOpen()
            {
                GameObject* cage = GetMap()->GetGameObject(m_cage);
                return cage && cage->GetGoState() == GO_STATE_ACTIVE;
            }

            void Speak()
            {
                Player* p = P();
                Creature* jailor = Jailor();
                if (!p || !jailor)
                {
                    return;
                }
                Hello(*p, *jailor);
                m_options = Options(*p);
                Select(*p, *jailor, 0);
                m_spoken = p->GetReqKillOrCastCurrentCount(24780, 39062);
            }

            void SpeakAgain()
            {
                Player* p = P();
                Creature* jailor = Jailor();
                if (p && jailor)
                {
                    Hello(*p, *jailor);
                    m_again = Options(*p);
                }
            }

            void Watch(uint32 ms)
            {
                Player* p = P();
                Creature* scout = Scout();
                if (!p || !scout || m_done)
                {
                    return;
                }
                m_opened = m_opened || CageOpen();
                if (!m_inPit && m_opened && Yards(*scout, m_pit.x, m_pit.y) < 1.5f)
                {
                    m_inPit = true;
                    m_waits = scout->getVictim() == NULL;
                    p->GetMap()->PlayerRelocation(p, m_pit.x + 4.0f, m_pit.y, Ground(m_pit.x + 4.0f, m_pit.y, m_pit.z), 3.14f);
                    m_nextMs = ms + 2500;
                    return;
                }
                if (!m_inPit || ms < m_nextMs)
                {
                    if (ms >= 45000)
                    {
                        Finish(false, "");
                    }
                    return;
                }
                if (!m_fought)
                {
                    m_fought = scout->getVictim() == p;
                    if (m_leaves)
                    {
                        p->GetMap()->PlayerRelocation(p, m_pit.x - 45.0f, m_pit.y, Ground(m_pit.x - 45.0f, m_pit.y, 14.0f), 0.0f);
                    }
                    else if (m_fought)
                    {
                        p->Combat().DealDamage(scout, scout->GetHealth(), NULL, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, NULL, false);
                    }
                    m_nextMs = ms + (m_leaves ? 12000 : 1000);
                    return;
                }
                if (m_leaves)
                {
                    bool const home = scout->IsAlive() && !scout->getVictim() &&
                                      scout->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_OOC_NOT_ATTACKABLE) &&
                                      Yards(*scout, m_pit.x, m_pit.y) > 8.0f;
                    p->GetMap()->PlayerRelocation(p, m_pit.standX, m_pit.standY, m_pit.standZ, 0.0f);
                    Hello(*p, *Jailor());
                    Finish(home && !CageOpen() && Options(*p) == 1, ", home " + Num(home) + ", cage open " + Num(CageOpen()) +
                           ", offered again " + Num(Options(*p)));
                    return;
                }
                bool const complete = p->GetQuestStatusMgr().GetQuestStatus(24780) == QUEST_STATUS_COMPLETE;
                Finish(complete && !scout->IsAlive(), ", complete " + Num(complete));
            }

            void Finish(bool ok, std::string const& more)
            {
                m_done = true;
                Verdict(Judge("pit", ok && m_options == 1 && m_again == 0 && m_spoken == 1 && m_opened && m_inPit && m_waits && m_fought,
                              "options " + Num(m_options) + " then " + Num(m_again) + ", spoken " + Num(m_spoken) + ", opened " +
                              Num(m_opened) + ", in the pit " + Num(m_inPit) + ", waits " + Num(m_waits) + ", fought " +
                              Num(m_fought) + more));
            }

            Pit const& m_pit;
            bool const m_leaves;
            ObjectGuid m_jailor;
            ObjectGuid m_scout;
            ObjectGuid m_cage;
            uint32 m_options = 0;
            uint32 m_again = 99;
            uint32 m_spoken = 0;
            uint32 m_nextMs = 0;
            bool m_opened = false;
            bool m_inPit = false;
            bool m_waits = false;
            bool m_fought = false;
            bool m_done = false;
        };

        /// 4610: the southern jailor offers a rogue his own quest, though the rogue has no challenge to meet yet.
        class EchoJailorQuest : public EchoScenario
        {
        public:
            EchoJailorQuest() : EchoScenario("echo-jailor-own-quest", 4610) {}

            void Prepare() override
            {
                Pit const& pit = kPits[0];
                Player* p = Troll(pit.standX, pit.standY, pit.standZ, CLASS_ROGUE);
                Creature* jailor = Spawn(39062, pit.standX + 1.5f, pit.standY, Ground(pit.standX + 1.5f, pit.standY, pit.standZ), 0.0f);
                if (!p || !jailor)
                {
                    Verdict("jailor=INVALID(spawn failed)");
                    return;
                }
                HandIn(*p, 24773);
                Hello(*p, *jailor);
                bool const offered = p->PlayerTalkClass->GetQuestMenu().HasItem(24774);
                Verdict(Judge("jailor", offered && Options(*p) == 0, "offered " + Num(offered) + ", options " + Num(Options(*p))));
            }
        };

        /// 4607: the whistle calls the hatchlings within its fifteen yards: each follows and counts once.
        class EchoWhistle : public EchoScenario
        {
        public:
            EchoWhistle() : EchoScenario("echo-whistle", 4607) {}

            void Prepare() override
            {
                float const x = -1160.0f;
                float const y = -5475.0f;
                Player* p = Troll(x, y, 12.0f);
                for (float yards : { 5.0f, 10.0f, 13.0f, 26.0f })
                {
                    if (Creature* c = Spawn(39157, x, y + yards, Ground(x, y + yards, 12.0f), 0.0f))
                    {
                        m_young.push_back(c->GetObjectGuid());
                    }
                }
                if (!p || m_young.size() != 4 || !Take(*p, 24623))
                {
                    Verdict("whistle=INVALID(spawn failed)");
                    return;
                }
                At(500, [this]() { Whistle(); });
                At(1500, [this]()
                {
                    m_following = Following();
                    m_count = P()->GetReqKillOrCastCurrentCount(24623, 39157);
                    Whistle();
                });
                At(2500, [this]()
                {
                    m_again = P()->GetReqKillOrCastCurrentCount(24623, 39157);
                    HandIn(*P(), 24623);
                });
                At(5000, [this]()
                {
                    uint32 left = 0;
                    for (ObjectGuid const& guid : m_young)
                    {
                        Creature* c = Get(guid);
                        left += c && c->IsAlive() ? 1 : 0;
                    }
                    Verdict(Judge("whistle", m_following == 3 && m_count == 3 && m_again == 3 && left == 1,
                                  "following " + Num(m_following) + ", counted " + Num(m_count) + " then " + Num(m_again) +
                                  ", left after the hand-in " + Num(left)));
                });
            }

        private:
            void Whistle() { P()->CastSpell(P(), 70874, true); }

            uint32 Following()
            {
                uint32 n = 0;
                for (ObjectGuid const& guid : m_young)
                {
                    n += Type(Get(guid)) == Motion::Kind::Follow ? 1 : 0;
                }
                return n;
            }

            std::vector<ObjectGuid> m_young;
            uint32 m_following = 0;
            uint32 m_count = 0;
            uint32 m_again = 0;
        };

        /// 4608: the rope puts the player on Swiftclaw, and the raptor pen takes him off and counts.
        class EchoSwiftclawRide : public EchoScenario
        {
        public:
            EchoSwiftclawRide() : EchoScenario("echo-swiftclaw-ride", 4608) {}

            void Prepare() override
            {
                Player* p = Troll(-1250.0f, -5452.0f, 15.0f);
                Creature* wild = Spawn(37989, -1258.0f, -5470.0f, Ground(-1258.0f, -5470.0f, 15.0f), 0.0f);
                if (!p || !wild || !Take(*p, 24626))
                {
                    Verdict("ride=INVALID(spawn failed)");
                    return;
                }
                m_wild = wild->GetObjectGuid();
                At(500, [this]() { P()->CastSpell(Get(m_wild), 70927, true); });
                At(2500, [this]()
                {
                    Player* p = P();
                    Creature* mount = Mount();
                    m_roped = p->GetReqKillOrCastCurrentCount(24626, 37989);
                    m_early = p->GetReqKillOrCastCurrentCount(24626, 38002);
                    Creature* wild = Get(m_wild);
                    m_gone = !wild || !wild->IsAlive();
                    if (mount)
                    {
                        m_mount = mount->GetObjectGuid();
                        m_steers = mount->GetCharmerGuid() == p->GetObjectGuid();
                        mount->GetMap()->CreatureRelocation(mount, -1305.0f, -5455.0f, Ground(-1305.0f, -5455.0f, 15.0f), 0.0f);
                    }
                });
                At(6000, [this]()
                {
                    Player* p = P();
                    uint32 const penned = p->GetReqKillOrCastCurrentCount(24626, 38002);
                    bool const off = !p->IsBoarded();
                    bool const left = !m_mount || !Get(m_mount);
                    Verdict(Judge("ride", m_roped == 1 && m_early == 0 && m_steers && m_gone && penned == 1 && off && left,
                                  "roped " + Num(m_roped) + ", steers " + Num(m_steers) + ", the wild one gone " + Num(m_gone) +
                                  ", penned " + Num(m_early) + " then " + Num(penned) + ", off " + Num(off) + ", raptor left " + Num(left)));
                });
            }

        private:
            Creature* Mount()
            {
                Player* p = P();
                return p && p->IsBoarded() ? Get(p->GetCharmGuid()) : NULL;
            }

            ObjectGuid m_wild;
            ObjectGuid m_mount;
            uint32 m_roped = 0;
            uint32 m_early = 0;
            bool m_steers = false;
            bool m_gone = false;
        };

        /// 4609: Jornun's raptor carries the player from the Hold to Morakki at the cove by itself.
        class EchoJornunRide : public EchoScenario
        {
        public:
            EchoJornunRide() : EchoScenario("echo-jornun-ride", 4609) {}

            void Prepare() override
            {
                Player* p = Troll(-1328.0f, -5561.0f, 21.5f);
                Load(-1066.0f, -5560.0f);
                Load(-803.0f, -5555.0f);
                Creature* jornun = Put(kJornun);
                if (!p || !jornun)
                {
                    Verdict("ride=INVALID(spawn failed)");
                    return;
                }
                HandIn(*p, 24626);
                Hello(*p, *jornun);
                m_before = Options(*p);
                Take(*p, 25035);
                Hello(*p, *jornun);
                m_options = Options(*p);
                Select(*p, *jornun, 0);
                for (uint32 ms = 1000; ms <= 110000; ms += 1000)
                {
                    At(ms, [this, ms]() { Watch(ms); });
                }
            }

        private:
            void Watch(uint32 ms)
            {
                Player* p = P();
                if (!p || m_done)
                {
                    return;
                }
                if (p->IsBoarded())
                {
                    m_boarded = true;
                    if (ms % 10000 == 0)
                    {
                        Log("at %.1f %.1f %.1f after %u ms", p->Where().X(), p->Where().Y(), p->Where().Z(), ms);
                    }
                }
                if ((m_boarded && !p->IsBoarded()) || ms >= 110000 || (!m_boarded && ms >= 5000))
                {
                    m_done = true;
                    float const yards = Yards(*p, -803.0f, -5555.7f);
                    Verdict(Judge("ride", m_before == 0 && m_options == 1 && m_boarded && !p->IsBoarded() && yards < 15.0f,
                                  "options " + Num(m_before) + " then " + Num(m_options) + ", boarded " + Num(m_boarded) + ", off " +
                                  Num(!p->IsBoarded()) + " " + Num(uint32(yards)) + " yards from Morakki after " + Num(ms) + " ms"));
                }
            }

            uint32 m_before = 0;
            uint32 m_options = 0;
            bool m_boarded = false;
            bool m_done = false;
        };

        /// 4611: the novices of the training grounds strike a training target for show: it loses no health to them, and
        /// all of a player's hit.
        class EchoTikiPractice : public EchoScenario
        {
        public:
            EchoTikiPractice() : EchoScenario("echo-tiki-practice", 4611) {}

            void Prepare() override
            {
                Player* p = Troll(-1172.0f, -5475.0f, 12.0f);
                Creature* target = Spawn(38038, -1148.0f, -5475.0f, Ground(-1148.0f, -5475.0f, 12.0f), 3.14f);
                static uint32 const kNovices[] = { 38268, 38272, 38278, 38279, 38280, 38281, 38282, 42619 };
                uint32 stand = 0;
                for (uint32 entry : kNovices)
                {
                    float const turn = float(stand++) * M_PI_F / 4.0f;
                    float const x = -1148.0f + 2.5f * std::cos(turn);
                    float const y = -5475.0f + 2.5f * std::sin(turn);
                    if (Creature* novice = Spawn(entry, x, y, Ground(x, y, 12.0f), turn + M_PI_F))
                    {
                        m_novices.push_back(novice->GetObjectGuid());
                    }
                }
                if (!p || !target || m_novices.size() != 8)
                {
                    Verdict("practice=INVALID(spawn failed)");
                    return;
                }
                m_target = target->GetObjectGuid();
                m_full = target->GetHealth();
                At(500, [this]() { Begin(); });
                At(20000, [this]() { End(); });
            }

        private:
            /// The world's novices see the target and attack it by themselves; here each is set on it.
            void Begin()
            {
                Creature* target = Get(m_target);
                for (ObjectGuid guid : m_novices)
                {
                    Creature* novice = Get(guid);
                    if (novice && target && novice->AI())
                    {
                        novice->AI()->AttackStart(target);
                    }
                }
            }

            void End()
            {
                Creature* target = Get(m_target);
                Player* p = P();
                uint32 fighting = 0;
                for (ObjectGuid guid : m_novices)
                {
                    Creature* novice = Get(guid);
                    fighting += novice && target && novice->getVictim() == target ? 1 : 0;
                }
                uint32 const left = target && target->IsAlive() ? target->GetHealth() : 0;
                uint32 after = left;
                if (left && p)
                {
                    uint32 damage = 5;
                    p->Combat().DealDamageMods(target, damage, NULL);
                    p->Combat().DealDamage(target, damage, NULL, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, NULL, false);
                    after = target->GetHealth();
                }
                Verdict(Judge("practice", fighting == 8 && left == m_full && after + 5 == left,
                              "novices at it " + Num(fighting) + ", its health " + Num(m_full) + ", after them " + Num(left) +
                              ", after a player's 5 " + Num(after)));
            }

            std::vector<ObjectGuid> m_novices;
            ObjectGuid m_target;
            uint32 m_full = 0;
        };
    }

    void RegisterEchoIslesScenarios(Runner& r)
    {
        r.Register(new EchoNextGivers());
        r.Register(new EchoSwiftclawSeen());
        r.Register(new EchoArtsCount());
        r.Register(new EchoCrabColour());
        r.Register(new EchoProvingPit("echo-proving-pit-south", 4604, kPits[0], false));
        r.Register(new EchoProvingPit("echo-proving-pit-north", 4605, kPits[1], false));
        r.Register(new EchoProvingPit("echo-proving-pit-left", 4606, kPits[0], true));
        r.Register(new EchoWhistle());
        r.Register(new EchoSwiftclawRide());
        r.Register(new EchoJornunRide());
        r.Register(new EchoJailorQuest());
        r.Register(new EchoTikiPractice());
    }
}
