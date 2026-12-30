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
 * @file ScenariosEchoIslesAttack.cpp
 * @brief The last quests of the troll starting zone, played by a level 5 orc at the real places with the client's own
 * packets: No More Mercy, Territorial Fetish, An Ancient Enemy and the two visions of Vol'jin.
 */

#include "Harness/Scenario.h"
#include "Harness/Harness.h"

#include "data/world/ObjectMgr.h"
#include "entities/creature/Creature.h"
#include "entities/creature/TemporarySummon.h"
#include "entities/item/Item.h"
#include "entities/player/Player.h"
#include "entities/player/PlayerRegistry.h"
#include "entities/player/inventory/InventoryMgr.h"
#include "entities/object/GossipDef.h"
#include "entities/player/quests/QuestStatusMgr.h"
#include "entities/unit/UnitAuras.h"
#include "entities/unit/UnitCasting.h"
#include "entities/unit/UnitCombat.h"
#include "maps/Map.h"
#include "maps/grid/CellImpl.h"
#include "maps/grid/GridNotifiersImpl.h"
#include "session/WorldSession.h"
#include "session/handlers/entities/NpcHandlers.h"
#include "session/handlers/entities/QuestHandlers.h"
#include "session/handlers/spells/SpellHandlers.h"
#include "Opcodes.h"
#include "WorldPacket.h"

#include <cmath>
#include <cstdio>
#include <memory>
#include <string>
#include <vector>

namespace Harness
{
    namespace
    {
        uint32 const kVoljin = 38225, kZarjira = 38306, kZuni = 38423, kVanira = 38437, kFire = 38542, kFlag = 38560;
        uint32 const kVoljinHold = 38966, kMorakki = 38442, kZuniSmall = 38930, kZuniGrown = 38932;
        uint32 const kAncientEnemy = 24814, kFetishQuest = 24813, kNoMercy = 24812, kBefore = 25035;
        uint32 const kMoreThanExpected = 24643;

        std::string N(uint64 v)
        {
            char buf[32];
            snprintf(buf, sizeof(buf), "%llu", (unsigned long long)v);
            return buf;
        }

        /// What every scenario here shares: the level 5 orc, the real actors and the client's packets.
        class TrollQuestScenario : public Scenario
        {
        public:
            TrollQuestScenario(char const* name, int order) : Scenario(name, order) {}
            bool UsesPlayer() const override { return true; }

        protected:
            ObjectGuid m_player;

            /// The orc (a rogue: the harness's Horde classes are rogue and hunter) at the place, level 5.
            Player* Orc(float x, float y, float z)
            {
                Load(x, y);
                Player* p = SpawnPlayer(x, y, z, 0.0f, CLASS_ROGUE);
                if (p)
                {
                    SetLevelAsResetDoes(p, 5);
                    m_player = p->GetObjectGuid();
                }
                return p;
            }

            Player* Me() const { return sPlayerRegistry.Find(m_player); }

            /// The world's spawn when the harness map carries it, else one made at its place.
            ObjectGuid Actor(uint32 lowGuid, uint32 entry, float x, float y, float z, float o)
            {
                Load(x, y);
                Creature* c = Find(lowGuid, entry);
                if (!c)
                {
                    c = Spawn(entry, x, y, z, o);
                }
                return c ? c->GetObjectGuid() : ObjectGuid();
            }

            void Stand(float x, float y, float z)
            {
                if (Player* p = Me())
                {
                    GetMap()->PlayerRelocation(p, x, y, z, p->Where().Facing());
                }
            }

            static void Rewarded(Player* p, uint32 quest)
            {
                QuestStatusData& data = p->GetQuestStatusMgr().Map()[quest];
                data.m_status = QUEST_STATUS_COMPLETE;
                data.m_rewarded = true;
            }

            static bool Take(Player* p, uint32 quest)
            {
                Quest const* q = sObjectMgr.GetQuestTemplate(quest);
                if (!q || !p->CanAddQuest(q, false))
                {
                    return false;
                }
                p->AddQuest(q, NULL);
                return true;
            }

            /// Talks to the creature and picks the option at `list`, as the client does both.
            void Gossip(ObjectGuid npc, int list)
            {
                Player* p = Me();
                if (!p)
                {
                    return;
                }
                WorldPacket hello(CMSG_GOSSIP_HELLO, 8);
                hello << npc;
                NpcHandlers::HandleGossipHello(*SessionOf(*p), hello);
                if (list < 0)
                {
                    return;
                }
                WorldPacket select(CMSG_GOSSIP_SELECT_OPTION, 8 + 4 + 4);
                select << npc << uint32(p->PlayerTalkClass->GetGossipMenu().GetMenuId()) << uint32(list);
                NpcHandlers::HandleGossipSelectOption(*SessionOf(*p), select);
            }

            void Reward(ObjectGuid npc, uint32 quest)
            {
                if (Player* p = Me())
                {
                    WorldPacket packet(CMSG_QUESTGIVER_CHOOSE_REWARD, 8 + 4 + 4);
                    packet << npc << uint32(quest) << uint32(0);
                    QuestHandlers::HandleQuestgiverChooseReward(*SessionOf(*p), packet);
                }
            }

            void Click(ObjectGuid npc)
            {
                if (Player* p = Me())
                {
                    WorldPacket packet(CMSG_SPELLCLICK, 8);
                    packet << npc;
                    SpellHandlers::HandleSpellClick(*SessionOf(*p), packet);
                }
            }
        };

        /**
         * S4630 `engine-ancient-enemy-fight`: the orc holds An Ancient Enemy beside Vol'jin on the hill over Spitescale
         * Cove. He picks Vol'jin's option, stamps out each fire that offers itself, and when Zar'jira has fallen asks
         * Vanira for the way home.
         *
         * `fight`: `speak=<credit for Vol'jin>,clicked=<fires he stamped>,zuni=<fell>,kill=<credit for Zar'jira>,
         * done=<quest complete>,home=<his teleport to Vol'jin in the Hold>`. OK at
         * `speak=1,clicked=3,zuni=1,kill=1,done=1,home=1`; without the script and rows all are 0.
         *
         * S4637 `engine-ancient-enemy-struck`: the same, by an orc who strikes Zar'jira whenever he can. The fires must
         * still take his clicks. `struck=<his blows on her>` leads the verdict and must not be 0.
         */
        class EngineAncientEnemyFight : public TrollQuestScenario
        {
        public:
            EngineAncientEnemyFight(char const* name, int order, bool strikes)
                : TrollQuestScenario(name, order), m_strikes(strikes) {}

            void Prepare() override
            {
                Player* p = Orc(-742.6f, -5613.0f, 25.2f);
                m_voljin = Actor(252717, kVoljin, -741.5f, -5615.5f, 25.11f, 0.87f);
                m_zuni = Actor(252718, kZuni, -748.0f, -5612.5f, 25.26f, 0.93f);
                m_vanira = Actor(252720, kVanira, -740.4f, -5617.3f, 25.01f, 0.86f);
                m_fires = { Actor(302893, kFire, -711.14f, -5574.35f, 26.05f, 0.0f),
                            Actor(302894, kFire, -706.94f, -5578.52f, 26.02f, 0.0f),
                            Actor(302895, kFire, -700.21f, -5579.72f, 26.02f, 0.0f) };
                m_zarjira = Actor(252719, kZarjira, -709.7f, -5582.7f, 25.59f, 3.93f);
                if (!p || !Take(p, kAncientEnemy))
                {
                    Verdict("fight=INVALID(no player or the quest cannot be taken)");
                    return;
                }
                At(1000, [this]() { Gossip(m_voljin, 0); });
                for (uint32 ms = 1500; ms <= 90000; ms += 500)
                {
                    At(ms, [this]() { Poll(); });
                }
                At(90500, [this]() { Finish(); });
            }

        private:
            void Poll()
            {
                Player* p = Me();
                Creature* zarjira = Get(m_zarjira);
                if (!p || !zarjira || m_done)
                {
                    return;
                }
                if (m_strikes && zarjira->IsTargetableForAttack() && !p->IsFriendlyTo(zarjira))
                {
                    p->Combat().DealDamage(zarjira, 1, NULL, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, NULL, false);
                    ++m_struck;
                }
                for (ObjectGuid const& guid : m_fires)
                {
                    Creature* fire = Get(guid);
                    if (fire && fire->HasFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK) && fire->Auras().HasAura(72250))
                    {
                        // up to it, and one fire a look
                        Stand(fire->Where().X() - 2.0f, fire->Where().Y() - 2.0f, fire->Where().Z());
                        Click(guid);
                        m_clicked += fire->Auras().HasAura(72250) ? 0 : 1;
                        break;
                    }
                }
                Creature* zuni = Get(m_zuni);
                m_zuniFell = m_zuniFell || (zuni && zuni->Auras().HasAura(29266));
                if (zarjira->Auras().HasAura(29266))
                {
                    m_done = true;
                    At(100, [this]() { Home(); });
                }
            }

            /// Vanira has said her lines: her option brings him to Vol'jin.
            void Home()
            {
                At(20000, [this]()
                {
                    Creature* vanira = Get(m_vanira);
                    Player* p = Me();
                    if (vanira && p)
                    {
                        Stand(vanira->Where().X() + 1.5f, vanira->Where().Y(), vanira->Where().Z());
                        Gossip(m_vanira, 0);
                        m_home = p->IsBeingTeleportedNear() &&
                                 std::fabs(p->GetTeleportDest().coord_x + 1316.6f) < 1.0f;
                    }
                    Finish();
                });
            }

            void Finish()
            {
                if (Finished())
                {
                    return;
                }
                Player* p = Me();
                uint32 const speak = p ? p->GetReqKillOrCastCurrentCount(kAncientEnemy, kVoljin) : 0;
                uint32 const kill = p ? p->GetReqKillOrCastCurrentCount(kAncientEnemy, kZarjira) : 0;
                uint32 const done = p && p->GetQuestStatusMgr().GetQuestStatus(kAncientEnemy) == QUEST_STATUS_COMPLETE;
                std::string const value = "fight=" + (m_strikes ? "struck=" + N(m_struck) + "," : std::string()) +
                                          "speak=" + N(speak) + ",clicked=" + N(m_clicked) +
                                          ",zuni=" + N(m_zuniFell) + ",kill=" + N(kill) +
                                          ",done=" + N(done) + ",home=" + N(m_home);
                bool const ok = speak == 1 && m_clicked == 3 && m_zuniFell && kill == 1 && done && m_home &&
                                (m_struck != 0) == m_strikes;
                Verdict(value + (ok ? "(OK: " : "(BUG: ") + "the Sea Witch is fought and both credits are given)");
            }

            ObjectGuid m_voljin, m_zarjira, m_zuni, m_vanira;
            std::vector<ObjectGuid> m_fires;
            bool const m_strikes;
            uint32 m_struck = 0;
            uint32 m_clicked = 0;
            bool m_zuniFell = false;
            bool m_done = false;
            bool m_home = false;
        };

        /**
         * S4631 `engine-ancient-enemy-reset`: as above, but the orc walks away while Zar'jira speaks her first line,
         * and comes back half a minute later.
         *
         * `reset`: `offered=<a fire clickable before the event>,running=<Vol'jin left his place>,back=<yards of Vol'jin
         * from it after>,shut=<Zar'jira not attackable again>,again=<Vol'jin's option starts it anew>`. OK at
         * `offered=0,running=1,back=0,shut=1,again=1`.
         */
        class EngineAncientEnemyReset : public TrollQuestScenario
        {
        public:
            EngineAncientEnemyReset() : TrollQuestScenario("engine-ancient-enemy-reset", 4631) {}

            void Prepare() override
            {
                Player* p = Orc(-742.6f, -5613.0f, 25.2f);
                m_voljin = Actor(252717, kVoljin, -741.5f, -5615.5f, 25.11f, 0.87f);
                m_zarjira = Actor(252719, kZarjira, -709.7f, -5582.7f, 25.59f, 3.93f);
                Actor(252718, kZuni, -748.0f, -5612.5f, 25.26f, 0.93f);
                Actor(252720, kVanira, -740.4f, -5617.3f, 25.01f, 0.86f);
                m_fire = Actor(302893, kFire, -711.14f, -5574.35f, 26.05f, 0.0f);
                if (!p || !Take(p, kAncientEnemy))
                {
                    Verdict("reset=INVALID(no player or the quest cannot be taken)");
                    return;
                }
                At(1000, [this]()
                {
                    Creature* fire = Get(m_fire);
                    m_offered = fire && fire->HasFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK);
                    Gossip(m_voljin, 0);
                });
                At(9000, [this]()
                {
                    m_running = Away() > 3.0f;
                    Stand(-900.0f, -5400.0f, 10.0f);
                });
                At(36000, [this]()
                {
                    m_back = uint32(Away());
                    Creature* zarjira = Get(m_zarjira);
                    m_shut = zarjira && zarjira->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_PASSIVE);
                    Stand(-742.6f, -5613.0f, 25.2f);
                });
                At(37000, [this]() { Gossip(m_voljin, 0); });
                At(45000, [this]()
                {
                    bool const again = Away() > 3.0f;
                    std::string const value = "reset=offered=" + N(m_offered) + ",running=" + N(m_running) +
                                              ",back=" + N(m_back) + ",shut=" + N(m_shut) + ",again=" + N(again);
                    bool const ok = !m_offered && m_running && m_back == 0 && m_shut && again;
                    Verdict(value + (ok ? "(OK: " : "(BUG: ") + "a fight nobody stays for starts anew)");
                });
            }

        private:
            float Away() const
            {
                Creature* voljin = Get(m_voljin);
                if (!voljin)
                {
                    return 0.0f;
                }
                float const dx = voljin->Where().X() - voljin->Spawn().X();
                float const dy = voljin->Where().Y() - voljin->Spawn().Y();
                return std::sqrt(dx * dx + dy * dy);
            }

            ObjectGuid m_voljin, m_zarjira, m_fire;
            bool m_offered = false;
            bool m_running = false;
            bool m_shut = false;
            uint32 m_back = 999;
        };

        /**
         * S4632 `engine-territorial-fetish`: the orc holds Territorial Fetish and uses its item at one Spitescale flag,
         * at the same flag again, and at a second flag.
         *
         * `fetish`: `first=<flags counted>,same=<after the same flag again>,second=<after the other flag>`. OK at
         * `first=1,same=1,second=2`; before, the spell found no target (0, 0, 0).
         */
        class EngineTerritorialFetish : public TrollQuestScenario
        {
        public:
            EngineTerritorialFetish() : TrollQuestScenario("engine-territorial-fetish", 4632) {}

            void Prepare() override
            {
                Player* p = Orc(-675.75f, -5592.7f, -8.1f);
                Actor(251600, kFlag, -675.75f, -5594.71f, -8.16f, 4.15f);
                Actor(251605, kFlag, -713.16f, -5589.05f, -11.85f, 1.29f);
                if (!p || !Take(p, kFetishQuest))
                {
                    Verdict("fetish=INVALID(no player or the quest cannot be taken)");
                    return;
                }
                At(1000, [this]() { Use(1); });
                At(6500, [this]() { m_first = Count(); Use(2); });
                At(12000, [this]()
                {
                    m_same = Count();
                    Stand(-713.16f, -5587.0f, -11.8f);
                });
                At(13000, [this]() { Use(3); });
                At(16000, [this]()
                {
                    std::string const value = "fetish=first=" + N(m_first) + ",same=" + N(m_same) +
                                              ",second=" + N(Count());
                    bool const ok = m_first == 1 && m_same == 1 && Count() == 2;
                    Verdict(value + (ok ? "(OK: " : "(BUG: ") + "each flag counts once while its fetish stands)");
                });
            }

        private:
            uint32 Count() const
            {
                Player* p = Me();
                return p ? p->GetReqKillOrCastCurrentCount(kFetishQuest, kFlag) : 0;
            }

            void Use(uint8 castCount)
            {
                Player* p = Me();
                Item* item = p ? p->GetInventoryMgr().GetItemByEntry(52065) : NULL;
                if (!item)
                {
                    Log("ERR no fetish in his bags");
                    return;
                }
                WorldPacket packet(CMSG_USE_ITEM, 32);
                packet << uint8(item->GetBagSlot()) << uint8(item->GetSlot()) << castCount << uint32(72070);
                packet << item->GetObjectGuid() << uint32(0) << uint8(0);
                packet << uint32(0);            // no explicit target
                SpellHandlers::HandleUseItem(*SessionOf(*p), packet);
            }

            uint32 m_first = 0;
            uint32 m_same = 0;
        };

        /**
         * S4633 `engine-zuni-in-the-cove`: the orc takes No More Mercy from Morakki in Spitescale Cove, walks 30 yards
         * further in, and then leaves the cove.
         *
         * `zuni`: `joined=<a level 4 form of Zuni by him>,follows=<within 10 yards after the walk>,left=<gone after he
         * left>`. OK at `joined=1,follows=1,left=1`.
         */
        class EngineZuniInTheCove : public TrollQuestScenario
        {
        public:
            EngineZuniInTheCove() : TrollQuestScenario("engine-zuni-in-the-cove", 4633) {}

            void Prepare() override
            {
                Player* p = Orc(-800.5f, -5555.0f, 4.6f);
                m_morakki = Actor(251635, kMorakki, -802.98f, -5555.74f, 4.60f, 5.78f);
                if (!p)
                {
                    Verdict("zuni=INVALID(no player)");
                    return;
                }
                Rewarded(p, kBefore);
                At(1000, [this]()
                {
                    Player* p = Me();
                    WorldPacket packet(CMSG_QUESTGIVER_ACCEPT_QUEST, 8 + 4 + 4);
                    packet << m_morakki << uint32(kNoMercy) << uint32(0);
                    QuestHandlers::HandleQuestgiverAcceptQuest(*SessionOf(*p), packet);
                });
                At(3000, [this]()
                {
                    Creature* zuni = MyZuni();
                    m_joined = zuni && zuni->GetEntry() == kZuniGrown;
                    Me()->SetHealth(Me()->GetMaxHealth() / 10);
                });
                for (uint32 ms = 3500; ms <= 8500; ms += 250)
                {
                    At(ms, [this]()
                    {
                        Creature* zuni = MyZuni(true);
                        m_heals = m_heals || (zuni && zuni->Casting().GetCurrentSpell(CURRENT_GENERIC_SPELL));
                    });
                }
                At(9000, [this]() { Stand(-775.0f, -5570.0f, 5.0f); });
                At(15000, [this]()
                {
                    Creature* zuni = MyZuni();
                    Player* p = Me();
                    m_follows = zuni && p && InReach(*zuni, *p, 10.0f);
                    Stand(-900.0f, -5400.0f, 10.0f);
                });
                At(17000, [this]()
                {
                    bool const left = !MyZuni(true);
                    std::string const value = "zuni=joined=" + N(m_joined) + ",heals=" + N(m_heals) +
                                              ",follows=" + N(m_follows) + ",left=" + N(left);
                    bool const ok = m_joined && m_heals && m_follows && left;
                    Verdict(value + (ok ? "(OK: " : "(BUG: ") + "Zuni goes into the cove with him and no further)");
                });
            }

        private:
            /// The Zuni summoned by this player: found once beside him, then followed by guid.
            Creature* MyZuni(bool known = false)
            {
                Player* p = Me();
                if (!p)
                {
                    return NULL;
                }
                if (m_zuni)
                {
                    return Get(m_zuni);
                }
                if (known)
                {
                    return NULL;
                }
                for (uint32 entry : { kZuniSmall, kZuniGrown })
                {
                    Creature* c = NULL;
                    typedef MaNGOS::NearestCreatureEntryWithLiveStateInObjectRangeCheck NearestZuni;
                    NearestZuni check(*p, entry, true, false, 60.0f);
                    MaNGOS::CreatureLastSearcher<NearestZuni> searcher(c, check);
                    Cell::VisitGridObjects(p, searcher, 60.0f);
                    if (c && c->IsTemporarySummon() &&
                        static_cast<TemporarySummon*>(c)->GetSummonerGuid() == p->GetObjectGuid())
                    {
                        m_zuni = c->GetObjectGuid();
                        return c;
                    }
                }
                return NULL;
            }

            ObjectGuid m_morakki, m_zuni;
            bool m_joined = false;
            bool m_heals = false;
            bool m_follows = false;
        };

        /**
         * S4634 `engine-vision-of-thrall` and S4635 `engine-vision-of-garrosh`: the orc hands An Ancient Enemy (4635:
         * More Than Expected) to Vol'jin in the Hold, watches until the vision's actors appear,
         * then walks 60 yards off.
         *
         * `vision`: `seen=<invisibility types he detects, 7 and 8>,gone=<none after he left>,replay=<gossip options
         * Vol'jin offers him after>`. OK for Thrall at `seen=8,gone=1,replay=1`, for Garrosh at
         * `seen=7,gone=1,replay=1`.
         */
        class EngineVision : public TrollQuestScenario
        {
        public:
            EngineVision(char const* name, int order, uint32 quest, uint32 appearsAtMs, std::string const& expected)
                : TrollQuestScenario(name, order), m_quest(quest), m_appearsAtMs(appearsAtMs), m_expected(expected) {}

            void Prepare() override
            {
                Player* p = Orc(-1316.6f, -5601.4f, 23.8f);
                m_voljin = Actor(251569, kVoljinHold, -1318.08f, -5603.77f, 23.80f, 0.84f);
                Actor(251568, 38003, -1322.48f, -5608.93f, 25.04f, 3.98f);
                Actor(302898, 38939, -1323.31f, -5609.9f, 25.31f, 0.93f);
                Actor(252972, 38938, -1321.64f, -5610.25f, 25.45f, 2.46f);
                Actor(252973, 38953, -1323.86f, -5608.56f, 25.45f, 5.48f);
                if (!p || !Take(p, m_quest))
                {
                    Verdict("vision=INVALID(no player or the quest cannot be taken)");
                    return;
                }
                p->CompleteQuest(m_quest);
                At(1000, [this]() { Reward(m_voljin, m_quest); });
                At(1000 + m_appearsAtMs, [this]()
                {
                    Player* p = Me();
                    if (p)
                    {
                        m_seen = std::string(p->Auras().HasAura(73147) ? "7" : "") +
                                 (p->Auras().HasAura(73148) ? "8" : "");
                        Stand(-1316.6f, -5540.0f, 23.8f);
                    }
                });
                At(3000 + m_appearsAtMs, [this]()
                {
                    Player* p = Me();
                    if (!p)
                    {
                        Verdict("vision=INVALID(the player was gone)");
                        return;
                    }
                    bool const gone = !p->Auras().HasAura(73147) && !p->Auras().HasAura(73148);
                    Stand(-1316.6f, -5601.4f, 23.8f);
                    Gossip(m_voljin, -1);
                    uint32 const replay = p->PlayerTalkClass->GetGossipMenu().MenuItemCount();
                    std::string const value = "vision=seen=" + (m_seen.empty() ? std::string("0") : m_seen) +
                                              ",gone=" + N(gone) + ",replay=" + N(replay);
                    bool const ok = m_seen == m_expected && gone && replay == 1;
                    Verdict(value + (ok ? "(OK: " : "(BUG: ") + "he sees the vision's actors while he stays)");
                });
            }

        private:
            uint32 m_quest;
            uint32 m_appearsAtMs;
            std::string m_expected;
            std::string m_seen;
            ObjectGuid m_voljin;
        };

        /**
         * S4636 `engine-ancient-enemy-opens`: the orc has handed in No More Mercy only, then Territorial Fetish too.
         *
         * `opens`: `one=<An Ancient Enemy offered after the one>,both=<after both>`. OK at `one=0,both=1`; before the
         * rows the one was enough.
         */
        class EngineAncientEnemyOpens : public TrollQuestScenario
        {
        public:
            EngineAncientEnemyOpens() : TrollQuestScenario("engine-ancient-enemy-opens", 4636) {}

            void Prepare() override
            {
                Orc(-800.5f, -5555.0f, 4.6f);
                At(500, [this]()
                {
                    Player* p = Me();
                    Quest const* quest = sObjectMgr.GetQuestTemplate(kAncientEnemy);
                    if (!p || !quest)
                    {
                        Verdict("opens=INVALID(no player or no quest)");
                        return;
                    }
                    Rewarded(p, kBefore);
                    Rewarded(p, kNoMercy);
                    bool const one = p->CanTakeQuest(quest, false);
                    Rewarded(p, kFetishQuest);
                    bool const both = p->CanTakeQuest(quest, false);
                    std::string const value = "opens=one=" + N(one) + ",both=" + N(both);
                    Verdict(value + (!one && both ? "(OK: " : "(BUG: ") + "it opens after both)");
                });
            }
        };
    }

    void RegisterEchoIslesAttackScenarios(Runner& r)
    {
        r.Register(new EngineAncientEnemyFight("engine-ancient-enemy-fight", 4630, false));
        r.Register(new EngineAncientEnemyReset());
        r.Register(new EngineTerritorialFetish());
        r.Register(new EngineZuniInTheCove());
        r.Register(new EngineVision("engine-vision-of-thrall", 4634, kAncientEnemy, 19000, "8"));
        r.Register(new EngineVision("engine-vision-of-garrosh", 4635, kMoreThanExpected, 8000, "7"));
        r.Register(new EngineAncientEnemyOpens());
        r.Register(new EngineAncientEnemyFight("engine-ancient-enemy-struck", 4637, true));
    }
}
