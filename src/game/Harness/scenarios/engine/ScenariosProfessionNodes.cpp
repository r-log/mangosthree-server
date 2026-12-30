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
 * @file ScenariosProfessionNodes.cpp
 * @brief Veins and herbs on the map: a pool keeps its number up, and steady gatherers shorten the wait (4500 to 4507).
 */

#include "Harness/Scenario.h"
#include "Harness/Harness.h"
#include "maps/GridMap.h"
#include "data/world/ObjectMgr.h"
#include "data/world/PoolManager.h"
#include "entities/gameobject/GameObject.h"
#include "entities/player/Player.h"
#include "entities/player/PlayerRegistry.h"
#include "maps/GatheringActivity.h"
#include "maps/Map.h"
#include "maps/MapPersistentStateMgr.h"
#include "maps/PoolSpawner.h"
#include "maps/grid/GridDefines.h"
#include "session/WorldSession.h"
#include "Utilities/WorldClock.h"

#include <memory>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace Harness
{
    namespace
    {
        const Pt PN = { -3122.6f, -261.3f, 46.0f };         ///< Mulgore
        const Pt PFAR = { -456.0f, -2652.0f, 96.0f };       ///< the Crossroads, another zone

        uint32 const kCopper = 1731;
        uint32 const kSilverleaf = 1617;
        uint32 const kFirstNodeGuid = 0x00E00000;           ///< spawns that live only in memory
        uint32 const kPoolEntries = 1u << 16;

        std::string Num(int64 v) { return std::to_string(v); }

        std::string Judge(char const* name, bool ok, std::string const& seen)
        {
            return std::string(name) + (ok ? "=OK(" : "=BUG(") + seen + ")";
        }

        /// A wait read within a second or two of its start.
        bool Near(int64 left, uint32 expected) { return left >= int64(expected) - 3 && left <= int64(expected) + 1; }

        /// The game objects of a pool.
        std::vector<uint32> Spots(uint16 pool)
        {
            std::vector<uint32> guids;
            for (PoolObject const& member : sPoolMgr.GetPoolGameObjects(pool).GetExplicitlyChanced())
            {
                guids.push_back(member.guid);
            }
            for (PoolObject const& member : sPoolMgr.GetPoolGameObjects(pool).GetEqualChanced())
            {
                guids.push_back(member.guid);
            }
            return guids;
        }

        uint32 SkillOfSpawn(uint32 guid)
        {
            GameObjectData const* data = sObjectMgr.GetGOData(guid);
            GameObjectInfo const* info = data ? ObjectMgr::GetGameObjectInfo(data->id) : NULL;
            return info ? GatheringSkillOf(*info) : 0;
        }

        bool OnMap(uint16 pool, uint32 map)
        {
            MapEntry const* entry = sPoolMgr.GetPoolTemplate(pool).mapEntry;
            return entry && entry->ID == map;
        }

        class NodeScenario : public Scenario
        {
        public:
            NodeScenario(char const* name, int order) : Scenario(name, order) {}
            bool UsesPlayer() const override { return true; }

        protected:
            /// A node emptied by a player, and the wait it was given.
            struct Taken
            {
                ObjectGuid node;
                uint32 guid = 0;
            };

            SpawnedPoolData& Up() { return GetMap()->GetPersistentState()->GetSpawnedPoolData(); }

            /// No spot's cell is loaded: the pool can be despawned and filled within one step, as no object is made.
            bool Unloaded(std::vector<uint32> const& spots) const
            {
                for (uint32 guid : spots)
                {
                    GameObjectData const* data = sObjectMgr.GetGOData(guid);
                    if (!data || GetMap()->IsCellLoaded(data->posX, data->posY))
                    {
                        return false;
                    }
                }
                return true;
            }

            std::vector<Player*> Gatherers(uint32 count)
            {
                GetMap()->Gathering().Clear();
                std::vector<Player*> players;
                for (uint32 i = 0; i < count; ++i)
                {
                    float const x = PN.x + 1.5f * i;
                    players.push_back(SpawnPlayer(x, PN.y, Ground(x, PN.y, PN.z), 0.0f));
                    if (!players.back())
                    {
                        players.clear();
                        break;
                    }
                }
                return players;
            }

            /// The end of a gathering: the open lock sends the loot, the player takes all of it and closes the window.
            static bool Empty(Player& p, GameObject& node)
            {
                p.SendLoot(node.GetObjectGuid(), LOOT_SKINNING);
                if (node.getLootState() != GO_ACTIVATED)
                {
                    return false;
                }
                node.loot.clear();
                SessionOf(p)->DoLootRelease(node.GetObjectGuid());
                return true;
            }

            /// A new node of `entry` at the player's feet, its delay 300 s, emptied by him.
            Taken Take(Player& p, uint32 entry = kCopper)
            {
                while (sObjectMgr.GetGOData(m_nextGuid))
                {
                    ++m_nextGuid;
                }
                uint32 const guid = m_nextGuid++;
                GameObjectData& data = sObjectMgr.NewGOData(guid);
                data = GameObjectData();
                data.id = entry;
                data.mapid = GetMap()->GetId();
                data.phaseMask = 1;
                data.posX = p.Where().X();
                data.posY = p.Where().Y();
                data.posZ = p.Where().Z();
                data.spawntimesecs = 300;
                data.animprogress = 100;
                data.go_state = GO_STATE_READY;
                data.spawnMask = 1;

                Taken taken;
                taken.guid = guid;
                GameObject* node = new GameObject;
                if (!node->LoadFromDB(guid, GetMap()))
                {
                    delete node;
                    sObjectMgr.DeleteGOData(guid);
                    m_broken = "node " + Num(entry) + " did not load";
                    return taken;
                }
                GetMap()->Add(node);
                taken.node = node->GetObjectGuid();
                if (!Empty(p, *node))
                {
                    m_broken = "node " + Num(entry) + " gave no loot window";
                }
                return taken;
            }

            /// The seconds the taken node still waits, read once; the node is then removed.
            int64 Left(Taken const& taken)
            {
                GameObject* node = taken.node ? GetMap()->GetGameObject(taken.node) : NULL;
                int64 const left = node && node->GetRespawnTime() ? int64(node->GetRespawnTime() - WorldClock::NowUnix()) : -1;
                if (node)
                {
                    node->AddObjectToRemoveList();
                }
                GetMap()->GetPersistentState()->SaveGORespawnTime(taken.guid, 0);
                sObjectMgr.DeleteGOData(taken.guid);
                return left;
            }

            static void Advance(uint32 seconds) { WorldClock::Step(seconds * IN_MILLISECONDS); }

            std::string m_broken;

        private:
            uint32 m_nextGuid = kFirstNodeGuid;
        };

        /// 4500: a pool with a limit of two or more holds its number: filled anew many times, and over many respawns of
        /// its members. On the pools of the harness map with at least twice as many members as their limit.
        class PoolStaysFull : public NodeScenario
        {
        public:
            PoolStaysFull() : NodeScenario("pool-with-a-limit-stays-full", 4500) {}

            void Prepare() override
            {
                At(500, [this]()
                {
                    MapPersistentState& state = *GetMap()->GetPersistentState();
                    uint32 pools = 0, fills = 0, shortFills = 0, respawns = 0, shortRespawns = 0;
                    for (uint32 id = 1; id < kPoolEntries && id < sPoolMgr.GetPoolTemplates().size() && pools < 4; ++id)
                    {
                        uint16 const pool = uint16(id);
                        uint32 const limit = sPoolMgr.GetPoolTemplate(pool).MaxLimit;
                        std::vector<uint32> const spots = Spots(pool);
                        if (limit < 2 || !OnMap(pool, GetMap()->GetId()) || spots.size() < 2 * limit ||
                            sPoolMgr.IsPartOfAPool<Pool>(pool) || !Unloaded(spots))
                        {
                            continue;
                        }
                        ++pools;
                        for (uint32 i = 0; i < 20; ++i, ++fills)
                        {
                            sPoolSpawner.DespawnPool(state, pool);
                            sPoolSpawner.SpawnPool(state, pool, true);
                            shortFills += Up().GetSpawnedObjects(pool) != limit ? 1 : 0;
                        }
                        for (uint32 i = 0; i < 20; ++i, ++respawns)
                        {
                            for (uint32 guid : spots)
                            {
                                if (Up().IsSpawnedObject<GameObject>(guid))
                                {
                                    sPoolSpawner.UpdatePool<GameObject>(state, pool, guid);
                                    break;
                                }
                            }
                            shortRespawns += Up().GetSpawnedObjects(pool) != limit ? 1 : 0;
                        }
                        sPoolSpawner.DespawnPool(state, pool);
                        for (uint32 guid : spots)
                        {
                            state.SaveGORespawnTime(guid, 0);
                        }
                        sPoolSpawner.SpawnPool(state, pool, true);
                    }
                    if (!pools)
                    {
                        Verdict("full=INVALID(no pool with a limit of 2 and twice as many members on this map)");
                        return;
                    }
                    Verdict(Judge("full", !shortFills, Num(shortFills) + " of " + Num(fills) + " fills short, " +
                                  Num(pools) + " pools") + " | " +
                            Judge("respawned", !shortRespawns, Num(shortRespawns) + " of " + Num(respawns) + " short"));
                });
            }
        };

        /// 4501: with five steady miners a copper vein waits 120 of its 300 s; a silverleaf of one of them waits 300,
        /// as miners do not hurry herbs; after they stop, a vein waits 300 again.
        class SteadyCrowd : public NodeScenario
        {
        public:
            SteadyCrowd() : NodeScenario("steady-gatherers-shorten-nodes", 4501) {}

            void Prepare() override
            {
                std::vector<Player*> const p = Gatherers(5);
                if (p.empty())
                {
                    Verdict("crowd=INVALID(spawn failed)");
                    return;
                }
                auto taken = std::make_shared<std::vector<Taken>>();
                auto crowd = std::make_shared<std::vector<int64>>();
                auto herb = std::make_shared<Taken>();
                auto herbLeft = std::make_shared<int64>(0);
                auto round = [this, p, taken]()
                {
                    for (Player* player : p)
                    {
                        taken->push_back(Take(*player));
                    }
                };
                auto drop = [this, taken]()
                {
                    for (Taken const& t : *taken)
                    {
                        Left(t);
                    }
                    taken->clear();
                };
                At(500, round);
                At(1000, [drop]() { drop(); Advance(6 * MINUTE); });
                At(1500, round);
                At(2000, [drop]() { drop(); });
                At(2500, [this, p, round, herb]()
                {
                    round();
                    *herb = Take(*p[0], kSilverleaf);
                });
                At(3000, [this, taken, crowd, herb, herbLeft]()
                {
                    for (Taken const& t : *taken)
                    {
                        crowd->push_back(Left(t));
                    }
                    taken->clear();
                    *herbLeft = Left(*herb);
                    Advance(16 * MINUTE);
                });
                At(3500, [this, p, taken]() { taken->push_back(Take(*p[0])); });
                At(4000, [this, taken, crowd, herbLeft]()
                {
                    int64 const after = Left(taken->front());
                    bool hurried = crowd->size() == 5;
                    std::string seen;
                    for (int64 left : *crowd)
                    {
                        hurried = hurried && Near(left, 120);
                        seen += (seen.empty() ? "" : ",") + Num(left);
                    }
                    if (!m_broken.empty())
                    {
                        Verdict("crowd=INVALID(" + m_broken + ")");
                        return;
                    }
                    Verdict(Judge("crowd", hurried, seen) + " | " + Judge("herbs", Near(*herbLeft, 300), Num(*herbLeft)) +
                            " | " + Judge("stopped", Near(after, 300), Num(after)));
                });
            }
        };

        /// 4502: two steady miners leave the delay at 300; a third who has taken three veins only just now does not
        /// count; the third steady one makes it 200, and the newcomer counts once his first vein is five minutes old (150).
        class TwoSteadyAndAVisitor : public NodeScenario
        {
        public:
            TwoSteadyAndAVisitor() : NodeScenario("short-visitor-does-not-hurry-nodes", 4502) {}

            void Prepare() override
            {
                std::vector<Player*> const p = Gatherers(4);
                if (p.empty())
                {
                    Verdict("two=INVALID(spawn failed)");
                    return;
                }
                Player* a = p[0]; Player* b = p[1]; Player* c = p[2]; Player* visitor = p[3];
                auto scratch = std::make_shared<std::vector<Taken>>();
                auto probe = std::make_shared<Taken>();
                auto reads = std::make_shared<std::vector<int64>>();
                auto take = [this, scratch](Player* player, uint32 times)
                {
                    for (uint32 i = 0; i < times; ++i)
                    {
                        scratch->push_back(Take(*player));
                    }
                };
                auto drop = [this, scratch]()
                {
                    for (Taken const& t : *scratch)
                    {
                        Left(t);
                    }
                    scratch->clear();
                };
                auto read = [this, probe, reads, drop]()
                {
                    reads->push_back(Left(*probe));
                    drop();
                };
                At(500, [take, a, b, c]() { take(a, 1); take(b, 1); take(c, 1); });
                At(1000, [drop]() { drop(); Advance(6 * MINUTE); });
                At(1500, [this, take, a, b, probe]() { take(a, 1); take(b, 2); *probe = Take(*a); });
                At(2000, read);                                             // a and b steady
                At(2500, [this, take, a, visitor, probe]() { take(visitor, 3); *probe = Take(*a); });
                At(3000, read);                                             // and the visitor
                At(3500, [this, take, a, c, probe]() { take(c, 2); *probe = Take(*a); });
                At(4000, [read]() { read(); Advance(6 * MINUTE); });       // and c
                At(4500, [this, a, probe]() { *probe = Take(*a); });
                At(5000, [this, read, reads]()                             // the visitor is no visitor any more
                {
                    read();
                    if (!m_broken.empty())
                    {
                        Verdict("two=INVALID(" + m_broken + ")");
                        return;
                    }
                    std::vector<int64> const& r = *reads;
                    Verdict(Judge("two", Near(r[0], 300), Num(r[0])) + " | " +
                            Judge("visitor", Near(r[1], 300), Num(r[1])) + " | " +
                            Judge("three", Near(r[2], 200), Num(r[2])) + " | " +
                            Judge("later", Near(r[3], 150), Num(r[3])));
                });
            }
        };

        /// 4503: of three steady miners one goes to another zone (the delay is 300 again), comes back (200), logs out
        /// (300) and logs in (200).
        class LeaverAndLoggedOut : public NodeScenario
        {
        public:
            LeaverAndLoggedOut() : NodeScenario("gatherer-leaving-or-logged-out-is-not-counted", 4503) {}

            void Prepare() override
            {
                std::vector<Player*> const p = Gatherers(3);
                if (p.empty())
                {
                    Verdict("three=INVALID(spawn failed)");
                    return;
                }
                Player* a = p[0]; Player* c = p[2];
                Load(PFAR.x, PFAR.y);
                if (GetMap()->GetTerrain()->GetZoneId(PFAR.x, PFAR.y, PFAR.z) ==
                    GetMap()->GetTerrain()->GetZoneId(PN.x, PN.y, PN.z))
                {
                    Verdict("three=INVALID(the far place is in the same zone)");
                    return;
                }
                float const homeX = c->Where().X(), homeY = c->Where().Y(), homeZ = c->Where().Z();
                auto scratch = std::make_shared<std::vector<Taken>>();
                auto probe = std::make_shared<Taken>();
                auto reads = std::make_shared<std::vector<int64>>();
                auto all = [this, p, scratch]()
                {
                    for (Player* player : p)
                    {
                        scratch->push_back(Take(*player));
                    }
                };
                auto drop = [this, scratch]()
                {
                    for (Taken const& t : *scratch)
                    {
                        Left(t);
                    }
                    scratch->clear();
                };
                auto take = [this, a, probe]() { *probe = Take(*a); };
                auto read = [this, probe, reads]() { reads->push_back(Left(*probe)); };
                At(500, all);
                At(1000, [drop]() { drop(); Advance(6 * MINUTE); });
                At(1500, all);
                At(2000, [drop]() { drop(); });
                At(2500, [all, take]() { all(); take(); });
                At(3000, [this, read, drop, c]()
                {
                    read();
                    drop();
                    GetMap()->PlayerRelocation(c, PFAR.x, PFAR.y, Ground(PFAR.x, PFAR.y, PFAR.z), 0.0f);
                });
                At(3500, take);
                At(4000, [this, read, c, homeX, homeY, homeZ]()
                {
                    read();
                    GetMap()->PlayerRelocation(c, homeX, homeY, homeZ, 0.0f);
                });
                At(4500, take);
                At(5000, [read, c]()
                {
                    read();
                    sPlayerRegistry.Remove(c);                              // as a logout: no such player on the map
                });
                At(5500, take);
                At(6000, [read, c]()
                {
                    read();
                    sPlayerRegistry.Add(c);
                });
                At(6500, take);
                At(7000, [this, read, reads]()
                {
                    read();
                    if (!m_broken.empty())
                    {
                        Verdict("three=INVALID(" + m_broken + ")");
                        return;
                    }
                    std::vector<int64> const& r = *reads;
                    Verdict(Judge("three", Near(r[0], 200), Num(r[0])) + " | " +
                            Judge("left", Near(r[1], 300), Num(r[1])) + " | " +
                            Judge("back", Near(r[2], 200), Num(r[2])) + " | " +
                            Judge("loggedOut", Near(r[3], 300), Num(r[3])) + " | " +
                            Judge("loggedIn", Near(r[4], 200), Num(r[4])));
                });
            }
        };

        /// 4504: with three steady miners the vein that follows a pooled one waits two thirds of its delay, in a loaded
        /// cell and in an unloaded one. A flat pool of veins of the harness map; the taken spot is left out of the next
        /// roll, and the pool's free spots are moved beside it (loaded) or three grids off (unloaded) in memory.
        class PooledNodeFollowsSooner : public NodeScenario
        {
        public:
            /// `several`: a pool with a limit above 1 (4507).
            PooledNodeFollowsSooner(char const* name, int order, bool several) : NodeScenario(name, order), m_several(several) {}

            void Prepare() override
            {
                uint16 const pool = FindPool();
                if (!pool)
                {
                    Verdict("loaded=INVALID(no flat vein pool with a free spot on this map)");
                    return;
                }
                GameObjectData const first = *sObjectMgr.GetGOData(Spots(pool).front());
                std::vector<Player*> p;
                GetMap()->Gathering().Clear();
                Load(first.posX, first.posY);
                for (uint32 i = 0; i < 3; ++i)
                {
                    p.push_back(SpawnPlayer(first.posX, first.posY, first.posZ, 0.0f));
                    if (!p.back())
                    {
                        Verdict("loaded=INVALID(spawn failed)");
                        return;
                    }
                }
                auto scratch = std::make_shared<std::vector<Taken>>();
                auto reads = std::make_shared<std::vector<std::string>>();
                auto all = [this, p, scratch]()
                {
                    for (Player* player : p)
                    {
                        scratch->push_back(Take(*player));
                    }
                };
                auto drop = [this, scratch]()
                {
                    for (Taken const& t : *scratch)
                    {
                        Left(t);
                    }
                    scratch->clear();
                };
                At(500, all);
                At(1000, [drop]() { drop(); Advance(6 * MINUTE); });
                At(1500, all);
                At(2000, [drop]() { drop(); });
                At(2500, all);
                At(3000, [this, drop, pool]() { drop(); Clear(pool); });
                At(3500, [this, pool, p]() { TakePooled(pool, *p[0], false); });
                At(4000, [this, pool, reads]() { reads->push_back(ReadFollower(pool, "unloaded", false)); });
                At(4500, [this, pool, p]() { TakePooled(pool, *p[0], true); });
                At(5000, [this, pool, reads]() { reads->push_back(ReadFollower(pool, "loaded", true)); });
                At(5500, [this, pool, reads]()
                {
                    sPoolSpawner.SpawnPool(*GetMap()->GetPersistentState(), pool, true);
                    if (!m_broken.empty())
                    {
                        Verdict("loaded=INVALID(" + m_broken + ")");
                        return;
                    }
                    Verdict((*reads)[0] + " | " + (*reads)[1]);
                });
            }

        private:
            /// A pool of its own (no mother) with more veins than its limit, all in one zone of this map and at least 120 s.
            uint16 FindPool()
            {
                for (uint32 id = 1; id < kPoolEntries && id < sPoolMgr.GetPoolTemplates().size(); ++id)
                {
                    uint16 const pool = uint16(id);
                    if (!OnMap(pool, GetMap()->GetId()) || sPoolMgr.IsPartOfAPool<Pool>(pool))
                    {
                        continue;
                    }
                    std::vector<uint32> const spots = Spots(pool);
                    uint32 const limit = sPoolMgr.GetPoolTemplate(pool).MaxLimit;
                    bool veins = spots.size() > limit && (limit > 1) == m_several;
                    uint32 zone = 0;
                    for (uint32 guid : spots)
                    {
                        veins = veins && SkillOfSpawn(guid) == SKILL_MINING && sObjectMgr.GetGOData(guid)->spawntimesecs >= 120;
                        if (veins)
                        {
                            GameObjectData const& at = *sObjectMgr.GetGOData(guid);
                            uint32 const here = GetMap()->GetTerrain()->GetZoneId(at.posX, at.posY, at.posZ);
                            veins = here && (!zone || here == zone);
                            zone = here;
                        }
                    }
                    if (veins)
                    {
                        return pool;
                    }
                }
                return 0;
            }

            /// Empties the pool and forgets its spots' respawn times.
            void Clear(uint16 pool)
            {
                MapPersistentState& state = *GetMap()->GetPersistentState();
                sPoolSpawner.DespawnPool(state, pool);
                for (uint32 guid : Spots(pool))
                {
                    state.SaveGORespawnTime(guid, 0);
                }
            }

            /// Fills the emptied pool, places its free spots, and has the player empty one that is up.
            void TakePooled(uint16 pool, Player& p, bool beside)
            {
                MapPersistentState& state = *GetMap()->GetPersistentState();
                std::vector<uint32> const spots = Spots(pool);
                sPoolSpawner.SpawnPool(state, pool, true);
                m_up.clear();
                m_taken = 0;
                for (uint32 guid : spots)
                {
                    if (Up().IsSpawnedObject<GameObject>(guid))
                    {
                        m_up.insert(guid);
                        m_taken = m_taken ? m_taken : guid;
                    }
                }
                GameObjectData const* data = m_taken ? sObjectMgr.GetGOData(m_taken) : NULL;
                if (!data)
                {
                    m_broken = "the pool has nothing up";
                    return;
                }
                m_normal = uint32(data->spawntimesecs);
                Load(data->posX, data->posY);
                GameObject* node = GetMap()->GetGameObject(ObjectGuid(HIGHGUID_GAMEOBJECT, data->id, m_taken));
                if (!node)
                {
                    node = new GameObject;
                    if (!node->LoadFromDB(m_taken, GetMap()))
                    {
                        delete node;
                        m_broken = "the pooled vein did not load";
                        return;
                    }
                    GetMap()->Add(node);
                }

                float const off = 3.0f * SIZE_OF_GRIDS;
                float const x = beside ? data->posX + 2.0f : data->posX + (data->posX > 0.0f ? -off : off);
                m_saved.clear();
                for (uint32 guid : spots)
                {
                    if (!m_up.count(guid))
                    {
                        GameObjectData& moved = sObjectMgr.NewGOData(guid);
                        m_saved.emplace_back(guid, moved);
                        moved.posX = x;
                        moved.posY = data->posY;
                        moved.posZ = data->posZ;
                    }
                }
                sPoolMgr.SetExcludeObject<GameObject>(pool, m_taken, true);
                GetMap()->PlayerRelocation(&p, node->Where().X(), node->Where().Y(), node->Where().Z(), 0.0f);
                if (!Empty(p, *node))
                {
                    m_broken = "the pooled vein gave no loot window";
                }
            }

            /// The wait of the spot that came up for the taken one; then the pool is emptied and its spawns put back.
            std::string ReadFollower(uint16 pool, char const* name, bool beside)
            {
                MapPersistentState& state = *GetMap()->GetPersistentState();
                std::vector<uint32> const spots = Spots(pool);
                int64 left = -1;
                bool placed = false;
                std::string seen;
                for (uint32 guid : spots)
                {
                    if (m_up.count(guid) || !Up().IsSpawnedObject<GameObject>(guid))
                    {
                        continue;
                    }
                    GameObjectData const* data = sObjectMgr.GetGOData(guid);
                    GameObject* node = GetMap()->GetGameObject(ObjectGuid(HIGHGUID_GAMEOBJECT, data->id, guid));
                    time_t const at = node ? node->GetRespawnTime() : state.GetGORespawnTime(guid);
                    left = at ? int64(at - WorldClock::NowUnix()) : 0;
                    seen += std::string(node ? ", object" : ", no object") + ", state " +
                            Num(node ? int64(node->getLootState()) : -1);
                    placed = GetMap()->IsCellLoaded(data->posX, data->posY) == beside;
                }
                sPoolMgr.SetExcludeObject<GameObject>(pool, m_taken, false);
                Clear(pool);
                for (auto const& saved : m_saved)
                {
                    sObjectMgr.NewGOData(saved.first) = saved.second;
                }
                if (left >= 0 && !placed)
                {
                    m_broken = std::string(name) + ": the follower's cell was not as staged";
                }
                uint32 const expected = m_normal * 2 / 3;
                return Judge(name, Near(left, expected), Num(left) + " of " + Num(m_normal) + seen);
            }

            std::set<uint32> m_up;
            std::vector<std::pair<uint32, GameObjectData>> m_saved;
            uint32 m_taken = 0;
            uint32 m_normal = 0;
            bool m_several;
        };

        /// 4506: two players have one vein open. One empties it; the other closes his window 100 seconds later, and the
        /// vein's wait of 300 goes on.
        class LateWindowLeavesTheWait : public NodeScenario
        {
        public:
            LateWindowLeavesTheWait() : NodeScenario("late-loot-window-leaves-the-nodes-wait", 4506) {}

            void Prepare() override
            {
                std::vector<Player*> const p = Gatherers(2);
                if (p.empty())
                {
                    Verdict("wait=INVALID(spawn failed)");
                    return;
                }
                Player* late = p[1];
                auto probe = std::make_shared<Taken>();
                At(500, [this, p, probe]() { *probe = Take(*p[0]); });
                At(1000, []() { Advance(100); });
                At(1500, [late, probe]() { SessionOf(*late)->DoLootRelease(probe->node); });
                At(2000, [this, probe]()
                {
                    int64 const left = Left(*probe);
                    Verdict(m_broken.empty() ? Judge("wait", Near(left, 200), Num(left)) : "wait=INVALID(" + m_broken + ")");
                });
            }
        };

        /// 4505: a spot of a mother pool that is picked again rolls its vein anew: with the other spots left out, and
        /// the vein that is up too, the spot's other kind comes up.
        class SpotPickedAgainRollsAnew : public NodeScenario
        {
        public:
            SpotPickedAgainRollsAnew() : NodeScenario("pool-spot-picked-again-rolls-its-node", 4505) {}

            void Prepare() override
            {
                At(500, [this]()
                {
                    MapPersistentState& state = *GetMap()->GetPersistentState();
                    uint16 const mother = FindMother();
                    if (!mother)
                    {
                        Verdict("rolled=INVALID(no mother pool of two-kind vein spots on this map)");
                        return;
                    }
                    sPoolSpawner.DespawnPool(state, mother);
                    sPoolSpawner.SpawnPool(state, mother, true);
                    uint16 child = 0;
                    std::vector<uint16> others;
                    for (PoolObject const& member : Children(mother))
                    {
                        if (!child && Up().IsSpawnedObject<Pool>(member.guid))
                        {
                            child = uint16(member.guid);
                        }
                        else
                        {
                            others.push_back(uint16(member.guid));
                        }
                    }
                    uint32 vein = 0;
                    for (uint32 guid : Spots(child))
                    {
                        vein = Up().IsSpawnedObject<GameObject>(guid) ? guid : vein;
                    }
                    if (!vein)
                    {
                        Verdict("rolled=INVALID(the mother has no vein up)");
                        return;
                    }
                    for (uint16 other : others)
                    {
                        sPoolMgr.SetExcludeObject<Pool>(mother, other, true);
                    }
                    sPoolMgr.SetExcludeObject<GameObject>(child, vein, true);
                    sPoolSpawner.UpdatePool<GameObject>(state, child, vein);

                    bool const stays = Up().IsSpawnedObject<GameObject>(vein);
                    uint32 rolled = 0;
                    for (uint32 guid : Spots(child))
                    {
                        rolled += guid != vein && Up().IsSpawnedObject<GameObject>(guid) ? 1 : 0;
                    }

                    sPoolMgr.SetExcludeObject<GameObject>(child, vein, false);
                    for (uint16 other : others)
                    {
                        sPoolMgr.SetExcludeObject<Pool>(mother, other, false);
                    }
                    sPoolSpawner.DespawnPool(state, mother);
                    for (PoolObject const& member : Children(mother))
                    {
                        for (uint32 guid : Spots(uint16(member.guid)))
                        {
                            state.SaveGORespawnTime(guid, 0);
                        }
                    }
                    sPoolSpawner.SpawnPool(state, mother, true);
                    Verdict(Judge("rolled", !stays && rolled == 1, "the old vein up " + Num(stays) + ", others up " +
                                  Num(rolled)));
                });
            }

        private:
            static std::vector<PoolObject> Children(uint16 mother)
            {
                std::vector<PoolObject> children = sPoolMgr.GetPoolPools(mother).GetExplicitlyChanced();
                std::vector<PoolObject> const& equal = sPoolMgr.GetPoolPools(mother).GetEqualChanced();
                children.insert(children.end(), equal.begin(), equal.end());
                return children;
            }

            uint16 FindMother()
            {
                for (uint32 id = 1; id < kPoolEntries && id < sPoolMgr.GetPoolTemplates().size(); ++id)
                {
                    uint16 const mother = uint16(id);
                    std::vector<PoolObject> const children = Children(mother);
                    if (children.empty() || !OnMap(mother, GetMap()->GetId()) || sPoolMgr.IsPartOfAPool<Pool>(mother))
                    {
                        continue;
                    }
                    bool fit = true;
                    for (PoolObject const& child : children)
                    {
                        std::vector<uint32> const spots = Spots(uint16(child.guid));
                        fit = fit && spots.size() >= 2 && sPoolMgr.GetPoolTemplate(uint16(child.guid)).MaxLimit == 1;
                        for (uint32 guid : spots)
                        {
                            fit = fit && SkillOfSpawn(guid) == SKILL_MINING;
                        }
                        fit = fit && Unloaded(spots);
                    }
                    if (fit)
                    {
                        return mother;
                    }
                }
                return 0;
            }
        };
    }

    void RegisterProfessionNodesScenarios(Runner& r)
    {
        r.Register(new PoolStaysFull());
        r.Register(new SteadyCrowd());
        r.Register(new TwoSteadyAndAVisitor());
        r.Register(new LeaverAndLoggedOut());
        r.Register(new PooledNodeFollowsSooner("steady-gatherers-shorten-the-following-pooled-node", 4504, false));
        r.Register(new SpotPickedAgainRollsAnew());
        r.Register(new LateWindowLeavesTheWait());
        r.Register(new PooledNodeFollowsSooner("steady-gatherers-shorten-the-node-of-a-larger-set", 4507, true));
    }
}
