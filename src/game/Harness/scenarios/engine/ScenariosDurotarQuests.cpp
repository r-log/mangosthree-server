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
 * @file ScenariosDurotarQuests.cpp
 * @brief The missing steps of the Durotar quests from Sen'jin Village to level 10 (4660 to 4672), each on the rows
 *        and scripts the world database binds.
 *
 * A level 10 orc rogue holds the quest; the givers, creatures and objects are spawned where the world has them, and
 * his clicks and item uses are the client's packets.
 */

#include "Harness/Scenario.h"
#include "Harness/Harness.h"
#include "ai/CreatureAI.h"
#include "data/world/ObjectMgr.h"
#include "data/world/QuestDef.h"
#include "entities/creature/Creature.h"
#include "entities/gameobject/GameObject.h"
#include "entities/item/Item.h"
#include "entities/object/GossipDef.h"
#include "entities/player/Player.h"
#include "entities/player/inventory/InventoryMgr.h"
#include "entities/player/quests/QuestStatusMgr.h"
#include "entities/unit/UnitAuras.h"
#include "entities/unit/UnitCombat.h"
#include "maps/Map.h"
#include "session/OpcodeTable.h"
#include "session/WorldSession.h"
#include "Opcodes.h"
#include "WorldPacket.h"

#include <string>
#include <utility>
#include <vector>

namespace Harness
{
    namespace
    {
        std::string Num(uint32 v)
        {
            return std::to_string(v);
        }

        /// A level 10 orc rogue standing at the spot given.
        class DurotarScenario : public Scenario
        {
        public:
            DurotarScenario(char const* name, int order, char const* category, float x, float y, float z)
                : Scenario(name, order), m_category(category), m_x(x), m_y(y), m_z(z) {}

            bool UsesPlayer() const override { return true; }

            void Prepare() override
            {
                Load(m_x, m_y);
                Player* p = SpawnPlayer(m_x, m_y, Ground(m_x, m_y, m_z), 0.0f, CLASS_ROGUE);
                StagePlan plan;
                plan.level = 10;
                if (!p || !StagePlayer(*p, plan))
                {
                    Judge(false, "refused: the player could not be staged");
                    return;
                }
                m_player = p->GetObjectGuid();
                Run(*p);
            }

        protected:
            virtual void Run(Player& p) = 0;

            void Judge(bool ok, std::string const& seen)
            {
                Verdict(std::string(m_category) + (ok ? "=OK(" : "=BUG(") + seen + ")");
            }

            Player* Me() const
            {
                for (OwnedPlayer const& owned : SpawnedPlayers())
                {
                    if (owned.guid == m_player)
                    {
                        return owned.player;
                    }
                }
                return NULL;
            }

            /// A creature of `entry` beside the player, `ahead` yards along x, `up` yards above the ground.
            Creature* Beside(uint32 entry, float ahead, float aside = 0.0f, float up = 0.0f)
            {
                float const x = m_x + ahead;
                float const y = m_y + aside;
                return Spawn(entry, x, y, Ground(x, y, m_z) + up, 3.14f);
            }

            static bool Take(Player& p, uint32 questId)
            {
                Quest const* quest = sObjectMgr.GetQuestTemplate(questId);
                if (!quest)
                {
                    return false;
                }
                p.AddQuest(quest, NULL);
                return p.FindQuestSlot(questId) < MAX_QUEST_LOG_SIZE;
            }

            static uint32 Count(Player& p, uint32 quest, int32 entry)
            {
                return p.GetReqKillOrCastCurrentCount(quest, entry);
            }

            static void Send(Player& p, uint16 opcode, WorldPacket& packet)
            {
                opcodeTable[opcode].handler(*SessionOf(p), packet);
            }

            static void Hello(Player& p, ObjectGuid npc)
            {
                WorldPacket packet(CMSG_GOSSIP_HELLO, 8);
                packet << npc;
                Send(p, CMSG_GOSSIP_HELLO, packet);
            }

            static void Select(Player& p, ObjectGuid npc, uint32 menu, uint32 option)
            {
                WorldPacket packet(CMSG_GOSSIP_SELECT_OPTION, 8 + 4 + 4);
                packet << npc << uint32(menu) << uint32(option);
                Send(p, CMSG_GOSSIP_SELECT_OPTION, packet);
            }

            static uint32 Options(Player& p)
            {
                return p.PlayerTalkClass->GetGossipMenu().MenuItemCount();
            }

            static void Click(Player& p, ObjectGuid unit)
            {
                WorldPacket packet(CMSG_SPELLCLICK, 8);
                packet << unit;
                Send(p, CMSG_SPELLCLICK, packet);
            }

            static bool Give(Player& p, uint32 itemEntry, uint32 count = 1)
            {
                ItemPosCountVec dest;
                return p.CanStoreNewItem(NULL_BAG, NULL_SLOT, dest, itemEntry, count) == EQUIP_ERR_OK &&
                       p.StoreNewItem(dest, itemEntry, true);
            }

            /// CMSG_USE_ITEM of an item he holds, with no target.
            static void Use(Player& p, uint32 itemEntry, uint32 spellId)
            {
                Item* item = p.GetInventoryMgr().GetItemByEntry(itemEntry);
                if (!item)
                {
                    return;
                }
                WorldPacket packet(CMSG_USE_ITEM, 1 + 1 + 1 + 4 + 8 + 4 + 1 + 4);
                packet << uint8(item->GetBagSlot()) << uint8(item->GetSlot()) << uint8(1) << uint32(spellId);
                packet << item->GetObjectGuid() << uint32(0) << uint8(0) << uint32(0);
                Send(p, CMSG_USE_ITEM, packet);
            }

            /// A blow of his, as a swing or a spell lands it: the victim's AI hears it first.
            static void Hit(Player& p, Creature& victim, uint32 damage)
            {
                p.Combat().DealDamageMods(&victim, damage, NULL);
                p.Combat().DealDamage(&victim, damage, NULL, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, NULL, false);
            }

        private:
            char const* m_category;
            float const m_x;
            float const m_y;
            float const m_z;
            ObjectGuid m_player;
        };

        /// 4660: a Northwatch Supply Crate is broken; it counts, and falls on its two carriers, who count too.
        class DurotarCrate : public DurotarScenario
        {
        public:
            DurotarCrate() : DurotarScenario("engine-durotar-crate-falls", 4660, "crate", -1013.0f, -4421.5f, 26.6f) {}

        protected:
            void Run(Player& p) override
            {
                Creature* one = Beside(39245, 2.0f, 1.3f);
                Creature* two = Beside(39249, 2.0f, -1.3f);
                Creature* crate = Beside(39251, 2.0f, 0.0f, 4.0f);
                if (!one || !two || !crate || !Take(p, 25167))
                {
                    Judge(false, "not staged");
                    return;
                }
                bool const hostile = !p.IsFriendlyTo(crate);
                Hit(p, *crate, crate->GetHealth());
                uint32 const crates = Count(p, 25167, 39251);
                uint32 const lugs = Count(p, 25167, 39245);
                Judge(hostile && !crate->IsAlive() && !one->IsAlive() && !two->IsAlive() && crates == 1 && lugs == 2,
                      "attackable " + Num(hostile) + ", crates " + Num(crates) + ", lugs " + Num(lugs));
            }
        };

        /// 4672: a crate struck once and left behind lets its attacker out of combat and is whole again.
        class DurotarCrateLeft : public DurotarScenario
        {
        public:
            DurotarCrateLeft() : DurotarScenario("engine-durotar-crate-left", 4672, "crate", -1013.0f, -4421.5f, 26.6f) {}

        protected:
            void Run(Player& p) override
            {
                Creature* crate = Beside(39251, 2.0f);
                if (!crate || !Take(p, 25167))
                {
                    Judge(false, "not staged");
                    return;
                }
                ObjectGuid const guid = crate->GetObjectGuid();
                Hit(p, *crate, 1);
                bool const fought = p.IsInCombat();
                p.GetMap()->PlayerRelocation(&p, p.Where().X() + 75.0f, p.Where().Y(), p.Where().Z(), 0.0f);
                At(10000, [this, guid, fought]()
                {
                    Creature* left = Get(guid);
                    bool const out = !Me()->IsInCombat();
                    bool const whole = left && left->GetHealth() == left->GetMaxHealth();
                    Judge(fought && out && whole,
                          "fought " + Num(fought) + ", out of combat " + Num(out) + ", whole " + Num(whole));
                });
            }
        };

        /// 4661: an attack plan sparkles for its quest, and clicking it burns it.
        class DurotarPlans : public DurotarScenario
        {
        public:
            DurotarPlans() : DurotarScenario("engine-durotar-attack-plan", 4661, "plan", -1067.0f, -4592.0f, 25.8f) {}

        protected:
            void Run(Player& p) override
            {
                if (!Take(p, 25169))
                {
                    Judge(false, "not staged");
                    return;
                }
                float const x = p.Where().X() + 1.0f;
                GameObject* plan = p.SummonGameObject(3189, x, p.Where().Y(), p.Where().Z(), 0.0f, 0);
                if (!plan)
                {
                    Judge(false, "no plan");
                    return;
                }
                bool const sparkles = plan->ActivateToQuest(&p);
                WorldPacket packet(CMSG_GAMEOBJ_USE, 8);
                packet << plan->GetObjectGuid();
                Send(p, CMSG_GAMEOBJ_USE, packet);
                uint32 const burned = Count(p, 25169, -3189);
                Judge(sparkles && burned == 1, "sparkles " + Num(sparkles) + ", burned " + Num(burned));
            }
        };

        /// 4662: the scorpid's Envenom lands while the extraction totem stands by: one sample.
        class DurotarVenom : public DurotarScenario
        {
        public:
            DurotarVenom() : DurotarScenario("engine-durotar-scorpid-venom", 4662, "venom", -996.0f, -4691.0f, 22.8f) {}

        protected:
            void Run(Player& p) override
            {
                Creature* scorpid = Beside(3125, 3.0f);
                if (!scorpid || !Take(p, 25165))
                {
                    Judge(false, "not staged");
                    return;
                }
                if (!p.GetInventoryMgr().GetItemByEntry(52505) && !Give(p, 52505))
                {
                    Judge(false, "no totem item");
                    return;
                }
                ObjectGuid const guid = scorpid->GetObjectGuid();
                At(500, [this, guid]()
                {
                    if (Creature* c = Get(guid))
                    {
                        c->AI()->AttackStart(Me());
                    }
                });
                // the cast comes 8 to 10 seconds into the fight and the totem stands 15
                At(3000, [this]() { Use(*Me(), 52505, 73673); });
                for (uint32 t = 1000; t < 16000; t += 1000)
                {
                    At(t, [this]() { Me()->SetHealth(Me()->GetMaxHealth()); });
                }
                At(16000, [this]()
                {
                    uint32 const samples = Count(*Me(), 25165, 39236);
                    Judge(samples == 1, "samples " + Num(samples));
                });
            }
        };

        /// 4663: Raider Jhash offers the ride, and the wolf takes him to Razor Hill.
        class DurotarRide : public DurotarScenario
        {
        public:
            DurotarRide() : DurotarScenario("engine-durotar-wolf-ride", 4663, "ride", -823.4f, -4883.0f, 19.5f) {}

        protected:
            void Run(Player& p) override
            {
                Creature* jhash = Beside(10676, 0.0f, -1.5f);
                if (!jhash || !Take(p, 25171))
                {
                    Judge(false, "not staged");
                    return;
                }
                Hello(p, jhash->GetObjectGuid());
                uint32 const options = Options(p);
                Select(p, jhash->GetObjectGuid(), 11189, 0);
                bool const riding = p.IsTaxiFlying();
                uint32 const mount = p.GetUInt32Value(UNIT_FIELD_MOUNTDISPLAYID);
                Judge(options == 1 && riding && mount == 2327,
                      "options " + Num(options) + ", riding " + Num(riding) + ", mount " + Num(mount));
            }
        };

        /// 4664: Fizzle's corpse gives up the orb with the hand on it.
        class DurotarFizzle : public DurotarScenario
        {
        public:
            DurotarFizzle() : DurotarScenario("engine-durotar-fizzled", 4664, "orb", 950.0f, -4160.0f, -8.0f) {}

        protected:
            void Run(Player& p) override
            {
                Creature* fizzle = Beside(3203, 2.0f);
                if (!fizzle || !Take(p, 25260))
                {
                    Judge(false, "not staged");
                    return;
                }
                ObjectGuid const guid = fizzle->GetObjectGuid();
                Hello(p, guid);
                uint32 const first = Options(p);
                Select(p, guid, 11240, 0);
                uint32 const second = Options(p);
                Select(p, guid, 57802, 0);
                At(5000, [this, first, second]()
                {
                    uint32 const orbs = Me()->GetInventoryMgr().GetItemCount(52580);
                    bool const done = Me()->GetQuestStatusMgr().GetQuestStatus(25260) == QUEST_STATUS_COMPLETE;
                    Judge(first == 1 && second == 2 && orbs == 1 && done,
                          "options " + Num(first) + " then " + Num(second) + ", orbs " + Num(orbs) + ", complete " +
                          Num(done));
                });
            }
        };

        /// 4665: the tether on a drowned lizard counts once, it discharges, and the corpse is hauled away.
        class DurotarTether : public DurotarScenario
        {
        public:
            DurotarTether()
                : DurotarScenario("engine-durotar-thunder-lizard", 4665, "tether", 833.0f, -4023.0f, -4.7f) {}

        protected:
            void Run(Player& p) override
            {
                Creature* lizard = Beside(39464, 2.0f);
                if (!lizard || !Take(p, 25236))
                {
                    Judge(false, "not staged");
                    return;
                }
                ObjectGuid const guid = lizard->GetObjectGuid();
                uint32 const health = p.GetHealth();
                At(500, [this, guid]()
                {
                    Click(*Me(), guid);
                    Click(*Me(), guid);
                });
                At(3800, [this, health]()
                {
                    m_removed = Count(*Me(), 25236, 39464);
                    m_hurt = Me()->GetHealth() < health;
                    m_tails = Me()->GetInventoryMgr().GetItemCount(58958);
                });
                At(6000, [this, guid]()
                {
                    Creature* left = Get(guid);
                    bool const gone = !left || !left->IsAlive();
                    Judge(m_removed == 1 && m_hurt && gone && !m_tails,
                          "removed " + Num(m_removed) + ", discharged " + Num(m_hurt) + ", hauled away " + Num(gone) +
                          ", tails cut " + Num(m_tails));
                });
            }

        private:
            uint32 m_removed = 0;
            uint32 m_tails = 0;
            bool m_hurt = false;
        };

        /// 4666: the spyglass finds the four, one a use, from Thonk's tower and nowhere else.
        class DurotarSpyglass : public DurotarScenario
        {
        public:
            DurotarSpyglass() : DurotarScenario("engine-durotar-spyglass", 4666, "spyglass", 30.0f, -4700.0f, 20.0f) {}

        protected:
            void Run(Player& p) override
            {
                if (!Take(p, 25187) || (!p.GetInventoryMgr().GetItemByEntry(52514) && !Give(p, 52514)))
                {
                    Judge(false, "not staged");
                    return;
                }
                Use(p, 52514, 73817);
                uint32 const away = Count(p, 25187, 39357);
                if (!Beside(39323, 2.0f))
                {
                    Judge(false, "no Thonk");
                    return;
                }
                for (uint32 t = 1000; t <= 4000; t += 1000)
                {
                    At(t, [this]() { Use(*Me(), 52514, 73817); });
                }
                At(5000, [this, away]()
                {
                    Player& me = *Me();
                    uint32 found = 0;
                    for (int32 credit = 39357; credit <= 39360; ++credit)
                    {
                        found += Count(me, 25187, credit);
                    }
                    bool const done = me.GetQuestStatusMgr().GetQuestStatus(25187) == QUEST_STATUS_COMPLETE;
                    Judge(away == 0 && found == 4 && done,
                          "away from the tower " + Num(away) + ", found " + Num(found) + ", complete " + Num(done));
                });
            }
        };

        /// 4667: handing in the quests of the four in the Watershed counts them as helped.
        class DurotarWatershed : public DurotarScenario
        {
        public:
            DurotarWatershed()
                : DurotarScenario("engine-durotar-watershed", 4667, "watershed", 49.0f, -4218.0f, 35.0f) {}

        protected:
            void Run(Player& p) override
            {
                Creature* raggaran = Beside(39326, 2.0f);
                Creature* misha = Beside(3193, 2.0f, 2.0f);
                Creature* zentaji = Beside(39324, 2.0f, -2.0f);
                if (!raggaran || !misha || !zentaji || !Take(p, 25188))
                {
                    Judge(false, "not staged");
                    return;
                }
                std::pair<uint32, Creature*> const handIns[] =
                    { { 25189, raggaran }, { 25192, raggaran }, { 25193, misha }, { 25195, zentaji } };
                for (auto const& handIn : handIns)
                {
                    Quest const* quest = sObjectMgr.GetQuestTemplate(handIn.first);
                    if (!quest || !Take(p, handIn.first))
                    {
                        Judge(false, "not taken " + Num(handIn.first));
                        return;
                    }
                    for (int i = 0; i < QUEST_ITEM_OBJECTIVES_COUNT; ++i)
                    {
                        if (quest->ReqItemId[i])
                        {
                            Give(p, quest->ReqItemId[i], quest->ReqItemCount[i]);
                        }
                    }
                    p.CompleteQuest(handIn.first);
                    WorldPacket packet(CMSG_QUESTGIVER_CHOOSE_REWARD, 8 + 4 + 4);
                    packet << handIn.second->GetObjectGuid() << uint32(handIn.first) << uint32(0);
                    Send(p, CMSG_QUESTGIVER_CHOOSE_REWARD, packet);
                }
                At(1000, [this]()
                {
                    std::string seen = "helped";
                    bool all = true;
                    for (int32 credit = 39331; credit <= 39334; ++credit)
                    {
                        uint32 const n = Count(*Me(), 25188, credit);
                        all = all && n == 1;
                        seen += " " + Num(n);
                    }
                    Judge(all, seen);
                });
            }
        };

        /// 4668: three plainstriders are hurt until they give up: they live, run off and count.
        class DurotarPlainstriders : public DurotarScenario
        {
        public:
            DurotarPlainstriders()
                : DurotarScenario("engine-durotar-plainstriders", 4668, "plainstrider", 350.0f, -3856.0f, 21.0f) {}

        protected:
            void Run(Player& p) override
            {
                if (!Take(p, 25194))
                {
                    Judge(false, "not staged");
                    return;
                }
                uint32 lived = 0;
                for (int i = 0; i < 3; ++i)
                {
                    Creature* strider = Beside(39337, 3.0f, 3.0f * float(i - 1));
                    if (!strider)
                    {
                        Judge(false, "no plainstrider");
                        return;
                    }
                    bool const open = !strider->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_OOC_NOT_ATTACKABLE);
                    Hit(p, *strider, strider->GetMaxHealth() * 2);
                    lived += open && strider->IsAlive() && !strider->getVictim() ? 1 : 0;
                }
                uint32 const returned = Count(p, 25194, 39336);
                Judge(lived == 3 && returned == 3, "lived " + Num(lived) + ", returned " + Num(returned));
            }
        };

        /// 4669: four injured grunts are talked to: each counts once and gets up.
        class DurotarGrunts : public DurotarScenario
        {
        public:
            DurotarGrunts() : DurotarScenario("engine-durotar-injured-grunts", 4669, "grunt", 99.7f, -4981.6f, 11.4f) {}

        protected:
            void Run(Player& p) override
            {
                if (!Take(p, 25179))
                {
                    Judge(false, "not staged");
                    return;
                }
                uint32 up = 0;
                for (int i = 0; i < 4; ++i)
                {
                    Creature* grunt = Beside(39270, 2.0f, 1.5f * float(i) - 2.0f);
                    if (!grunt)
                    {
                        Judge(false, "no grunt");
                        return;
                    }
                    Hello(p, grunt->GetObjectGuid());
                    Hello(p, grunt->GetObjectGuid());
                    up += grunt->Auras().HasAura(76143) ? 0 : 1;
                }
                uint32 const rescued = Count(p, 25179, 39270);
                Judge(up == 4 && rescued == 4, "up " + Num(up) + ", rescued " + Num(rescued));
            }
        };

        /// 4670: the three on the coast are challenged, turn on him, yield alive and are friendly again.
        class DurotarChallengers : public DurotarScenario
        {
        public:
            DurotarChallengers()
                : DurotarScenario("engine-durotar-challengers", 4670, "challenge", -100.0f, -5000.0f, 10.0f) {}

        protected:
            void Run(Player& p) override
            {
                std::pair<uint32, uint32> const fights[] = { { 25257, 39351 }, { 25258, 39353 }, { 25259, 39352 } };
                uint32 offered = 0;
                std::vector<ObjectGuid> fought;
                for (int i = 0; i < 3; ++i)
                {
                    Creature* him = Beside(fights[i].second, 2.0f, 2.0f * float(i - 1));
                    if (!him || !Take(p, fights[i].first))
                    {
                        Judge(false, "not staged");
                        return;
                    }
                    m_factions[i] = him->getFaction();
                    Hello(p, him->GetObjectGuid());
                    offered += Options(p);
                    Select(p, him->GetObjectGuid(), 0, 0);
                    if (him->IsHostileTo(&p) && him->getVictim() == &p)
                    {
                        fought.push_back(him->GetObjectGuid());
                    }
                    Hit(p, *him, him->GetMaxHealth() * 2);
                }
                At(1000, [this, offered, fought]()
                {
                    std::pair<uint32, uint32> const quests[] = { { 25257, 39351 }, { 25258, 39353 }, { 25259, 39352 } };
                    uint32 won = 0;
                    for (size_t i = 0; i < fought.size() && i < 3; ++i)
                    {
                        Creature* him = Get(fought[i]);
                        won += him && him->IsAlive() && !him->getVictim() && him->getFaction() == m_factions[i] &&
                               him->GetHealth() == him->GetMaxHealth() &&
                               Count(*Me(), quests[i].first, quests[i].second) == 1 ? 1 : 0;
                    }
                    Judge(offered == 3 && won == 3, "offered " + Num(offered) + ", won " + Num(won));
                });
            }

        private:
            uint32 m_factions[3] = { 0, 0, 0 };
        };
        /// 4671: Shin's fable puts him on the wolf, ends at a kodo and brings him back as he was.
        class DurotarFable : public DurotarScenario
        {
        public:
            DurotarFable() : DurotarScenario("engine-durotar-wolf-fable", 4671, "fable", 1283.0f, -4336.4f, 34.2f) {}

        protected:
            void Run(Player& p) override
            {
                Creature* shin = Beside(39380, 2.0f);
                if (!shin || !Take(p, 25205))
                {
                    Judge(false, "not staged");
                    return;
                }
                Hello(p, shin->GetObjectGuid());
                uint32 const options = Options(p);
                Select(p, shin->GetObjectGuid(), 11209, 0);
                At(1000, [this, options]()
                {
                    Player& me = *Me();
                    bool const riding = !me.GetCharmGuid().IsEmpty() && me.Auras().HasAura(73919);
                    if (!Beside(39365, 3.0f, 3.0f))
                    {
                        Judge(false, "no kodo");
                        return;
                    }
                    At(16000, [this, options, riding]()
                    {
                        Player& me = *Me();
                        uint32 const told = Count(me, 25205, 39365);
                        bool const clean = me.GetCharmGuid().IsEmpty() && !me.Auras().HasAura(73919) &&
                                           !me.Auras().HasAura(73841);
                        Judge(options == 1 && riding && told == 1 && clean,
                              "options " + Num(options) + ", riding " + Num(riding) + ", told " + Num(told) +
                              ", clean " + Num(clean));
                    });
                });
            }
        };
    }

    void RegisterDurotarQuestsScenarios(Runner& r)
    {
        r.Register(new DurotarCrate());
        r.Register(new DurotarPlans());
        r.Register(new DurotarVenom());
        r.Register(new DurotarRide());
        r.Register(new DurotarFizzle());
        r.Register(new DurotarTether());
        r.Register(new DurotarSpyglass());
        r.Register(new DurotarWatershed());
        r.Register(new DurotarPlainstriders());
        r.Register(new DurotarGrunts());
        r.Register(new DurotarChallengers());
        r.Register(new DurotarFable());
        r.Register(new DurotarCrateLeft());
    }
}
