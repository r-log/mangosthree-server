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
 * @file ScenariosProfessionFishing.cpp
 * @brief Fishing: junk below a water's skill, the catches a point takes, sea and inland water, the pool loot, the
 *        season of a fish, a cast as a client makes it, the linked sets of pools and their wait, and a pole with a
 *        lure, a list cleared of junk and an old zone's two waters (4700 to 4711).
 */

#include "Harness/Scenario.h"
#include "Harness/Harness.h"
#include "app/GameEventScheduler.h"
#include "data/stores/FishingRules.h"
#include "data/world/GameEventMgr.h"
#include "data/world/LootStore.h"
#include "data/world/ObjectMgr.h"
#include "data/world/PoolManager.h"
#include "economy/LootMgr.h"
#include "entities/gameobject/GameObject.h"
#include "entities/item/Item.h"
#include "entities/player/Player.h"
#include "entities/player/PlayerRegistry.h"
#include "entities/player/inventory/InventoryMgr.h"
#include "entities/unit/UnitCasting.h"
#include "maps/GatheringActivity.h"
#include "maps/Map.h"
#include "maps/MapPersistentStateMgr.h"
#include "maps/PoolSpawner.h"
#include "session/WorldSession.h"
#include "session/handlers/spells/SpellHandlers.h"
#include "session/packets/spells/CastTargetsPacket.h"
#include "spells/pipeline/Spell.h"
#include "Utilities/WorldClock.h"
#include "Opcodes.h"
#include "WorldPacket.h"

#include <algorithm>
#include <memory>
#include <set>
#include <string>
#include <vector>

namespace Harness
{
    namespace
    {
        const Pt UL_INLAND = { -8487.5f, 604.2f, 148.94f };     ///< open water of the Oasis of Vir'sar, Uldum
        const Pt UL_SHORE = { -8558.3f, 258.3f, 151.74f };      ///< dry ground with the same water north of it
        const Pt UL_SEA = { -9937.5f, -2904.2f, 0.0f };         ///< the sea off Uldum
        const Pt SB_SEA = { -1937.5f, -3820.8f, 0.0f };         ///< the sea off the Southern Barrens
        const Pt PN = { -3122.6f, -261.3f, 46.0f };             ///< Mulgore
        const Pt HYJAL = { 5458.3f, -3504.2f, 1558.89f };       ///< open water of Nordrassil, Mount Hyjal
        const Pt AV_INLAND = { 2916.7f, -2679.2f, 210.22f };    ///< open water of Xavian, Ashenvale
        const Pt AV_SEA = { 4233.3f, 3700.0f, 0.0f };           ///< the sea off Ashenvale

        uint32 const kFishing = 7620;
        uint32 const kPole = 6256;
        uint32 const kStrongPole = 6365;                        ///< +5 fishing
        uint32 const kBauble = 6529;
        uint32 const kBaubleSpell = 8087;                       ///< +25 fishing for 10 minutes
        uint32 const kSchool = 180683;                          ///< Firefin Snapper School
        uint32 const kFirstPoolGuid = 0x00E10000;               ///< spawns that live only in memory

        std::set<uint32> const kJunk = { 45188, 45189, 45190, 45191, 45194, 45195, 45196, 45197, 45198, 45199,
                                         45200, 45201, 45202 };

        std::string Num(int64 v) { return std::to_string(v); }

        std::string Judge(char const* name, bool ok, std::string const& seen)
        {
            return std::string(name) + (ok ? "=OK(" : "=BUG(") + seen + ")";
        }

        /// What a run of casts brought up.
        struct Haul
        {
            uint32 casts = 0;
            uint32 floats = 0;              ///< casts that put a bobber on the water
            uint32 windows = 0;             ///< casts that opened a loot window
            uint32 junk = 0;                ///< windows with junk
            uint32 single = 0;              ///< windows with exactly one catch
            std::set<uint32> items;         ///< everything seen in a window that was not junk

            std::string Seen() const
            {
                std::string out = Num(floats) + " bobbers and " + Num(windows) + " windows of " + Num(casts) +
                                  " casts, " + Num(junk) + " junk, items";
                for (uint32 item : items)
                {
                    out += " " + Num(item);
                }
                return out;
            }
        };

        class FishingScenario : public Scenario
        {
        public:
            FishingScenario(char const* name, int order) : Scenario(name, order) {}
            bool UsesPlayer() const override { return true; }

        protected:
            /// A level 85 fisher at `at` with `skill` of `max` and the pole in hand, facing north.
            Player* Angler(Pt const& at, uint16 skill, uint16 max = 525, uint32 pole = kPole)
            {
                Player* p = SpawnPlayer(at.x, at.y, at.z, 0.0f);
                if (!p)
                {
                    return NULL;
                }
                StagePlan plan;
                plan.level = 85;
                plan.spells.push_back(kFishing);
                if (!StagePlayer(*p, plan))
                {
                    return NULL;
                }
                p->SetSkill(SKILL_FISHING, skill, max);
                // the pole needs both hands, which the new character has weapons in
                for (uint8 slot : { EQUIPMENT_SLOT_MAINHAND, EQUIPMENT_SLOT_OFFHAND })
                {
                    if (p->GetInventoryMgr().GetItemByPos(INVENTORY_SLOT_BAG_0, slot))
                    {
                        p->DestroyItem(INVENTORY_SLOT_BAG_0, slot, true);
                    }
                }
                uint16 dest = 0;
                if (p->CanEquipNewItem(NULL_SLOT, dest, pole, false) != EQUIP_ERR_OK ||
                    !p->EquipNewItem(dest, pole, true))
                {
                    return NULL;
                }
                return p;
            }

            /// Casts `count` times, the bobber bitten at once each time, and closes each window.
            Haul Fish(Player& p, uint32 count)
            {
                Haul haul;
                uint16 const skill = p.GetPureSkillValue(SKILL_FISHING);
                uint16 const max = p.GetPureMaxSkillValue(SKILL_FISHING);
                for (uint32 i = 0; i < count; ++i)
                {
                    p.SetSkill(SKILL_FISHING, skill, max);          // a catch may have raised it
                    ++haul.casts;
                    // the cast before is over but still in its slot until the next tick, and a quarter second must pass
                    p.Casting().InterruptNonMeleeSpells(false);
                    p.Casting().RemoveSpellCooldown(kFishing);
                    p.CastSpell(&p, kFishing, true);
                    ObjectGuid const bobber = p.GetChannelObjectGuid();
                    GameObject* go = bobber ? GetMap()->GetGameObject(bobber) : NULL;
                    if (!go)
                    {
                        continue;
                    }
                    ++haul.floats;
                    go->SetLootState(GO_READY);
                    go->Use(&p);
                    if (p.GetLootGuid() != bobber)
                    {
                        continue;
                    }
                    ++haul.windows;
                    uint32 catches = 0;
                    bool junk = false;
                    for (LootItem const& item : go->loot.items)
                    {
                        if (!item.AllowedForPlayer(&p, go))
                        {
                            continue;                               // the other season's fish
                        }
                        ++catches;
                        if (kJunk.count(item.itemid))
                        {
                            junk = true;
                        }
                        else
                        {
                            haul.items.insert(item.itemid);
                        }
                    }
                    haul.single += catches == 1 ? 1 : 0;
                    haul.junk += junk ? 1 : 0;
                    p.GetSession()->DoLootRelease(bobber);
                }
                return haul;
            }

            /// Whether junk came up in `low` to `high` percent of the casts, every one of which opened a window.
            static std::string Junk(char const* name, Haul const& haul, uint32 low, uint32 high)
            {
                return Judge(name, haul.windows == haul.casts && haul.junk * 100 >= low * haul.casts &&
                             haul.junk * 100 <= high * haul.casts, haul.Seen());
            }
        };

        /// 4700: at half the 650 of Uldum's water, three casts in four bring junk; at 650 none does.
        class JunkBySkill : public FishingScenario
        {
        public:
            JunkBySkill() : FishingScenario("fishing-junk-by-missing-skill", 4700) {}

            void Prepare() override
            {
                Player* half = Angler(UL_INLAND, 325);
                Player* full = Angler(UL_INLAND, 650, 700);
                if (!half || !full)
                {
                    Verdict("junk=INVALID(spawn failed)");
                    return;
                }
                At(1000, [this, half, full]()
                {
                    Haul const atHalf = Fish(*half, 400);
                    Haul const atFull = Fish(*full, 200);
                    Verdict(Junk("half", atHalf, 65, 85) + " | " + Junk("full", atFull, 0, 0));
                });
            }
        };

        /// 4701: from 450 a point takes 5.5 catches on average and never more than 13, from 100 1.6 and never more
        /// than 2.
        class CatchesAPoint : public FishingScenario
        {
        public:
            CatchesAPoint() : FishingScenario("fishing-catches-a-point", 4701) {}

            void Prepare() override
            {
                Player* p = Angler(PN, 1);
                if (!p)
                {
                    Verdict("gain=INVALID(spawn failed)");
                    return;
                }
                At(1000, [this, p]()
                {
                    std::string const high = Band(*p, "high", 450, 520, 420, 680, 13);
                    std::string const low = Band(*p, "low", 150, 199, 130, 190, 2);
                    Verdict(high + " | " + low);
                });
            }

        private:
            /// Catches from `from` to `to`: the mean catches a point in hundredths, and the longest wait.
            static std::string Band(Player& p, char const* name, uint16 from, uint16 to, uint32 least, uint32 most,
                                    uint32 longest)
            {
                p.SetSkill(SKILL_FISHING, from, 525);
                uint32 catches = 0, since = 0, worst = 0;
                uint16 value = from;
                while (value < to && catches < 5000)
                {
                    ++catches;
                    ++since;
                    p.UpdateFishingSkill();
                    if (p.GetPureSkillValue(SKILL_FISHING) != value)
                    {
                        value = p.GetPureSkillValue(SKILL_FISHING);
                        worst = std::max(worst, since);
                        since = 0;
                    }
                }
                uint32 const average = catches * 100 / (to - from);
                return Judge(name, value == to && average >= least && average <= most && worst <= longest,
                             "hundredths " + Num(average) + ", longest " + Num(worst));
            }
        };

        /// 4702: the sea off the Southern Barrens asks 225: at 112 about three casts in four bring junk.
        class ZoneThatHadNoSkill : public FishingScenario
        {
        public:
            ZoneThatHadNoSkill() : FishingScenario("fishing-southern-barrens-asks-a-skill", 4702) {}

            void Prepare() override
            {
                Player* p = Angler(SB_SEA, 112);
                if (!p)
                {
                    Verdict("barrens=INVALID(spawn failed)");
                    return;
                }
                At(1000, [this, p]()
                {
                    Verdict(Junk("barrens", Fish(*p, 300), 62, 88));
                });
            }
        };

        /// 4703: Uldum's sea gives Murglesnout, Sagefish and Eel, its inland water Sharptooth, Catfish and Mudfish.
        class SeaAndInland : public FishingScenario
        {
        public:
            SeaAndInland() : FishingScenario("fishing-sea-and-inland-apart", 4703) {}

            void Prepare() override
            {
                Player* sea = Angler(UL_SEA, 650, 700);
                Player* inland = Angler(UL_INLAND, 650, 700);
                if (!sea || !inland)
                {
                    Verdict("waters=INVALID(spawn failed)");
                    return;
                }
                At(1000, [this, sea, inland]()
                {
                    Haul const atSea = Fish(*sea, 200);
                    Haul const atLand = Fish(*inland, 200);
                    Verdict(Judge("sea", Only(atSea, { 53069, 53072, 53070 }, { 52985, 52326 }), atSea.Seen()) + " | " +
                            Judge("inland", Only(atLand, { 53062, 53068, 53066 }, { 52326 }), atLand.Seen()));
                });
            }

        private:
            /// Every fish of `wanted` came up, and nothing but them and `also`.
            static bool Only(Haul const& haul, std::set<uint32> const& wanted, std::set<uint32> const& also)
            {
                for (uint32 item : wanted)
                {
                    if (!haul.items.count(item))
                    {
                        return false;
                    }
                }
                for (uint32 item : haul.items)
                {
                    if (!wanted.count(item) && !also.count(item))
                    {
                        return false;
                    }
                }
                return true;
            }
        };

        /// 4704: Cannon's Inferno gives its lava catches, the two Cataclysm schools their fish.
        class CatchLists : public FishingScenario
        {
        public:
            CatchLists() : FishingScenario("fishing-lava-and-school-loot", 4704) {}

            void Prepare() override
            {
                Player* p = Angler(PN, 1);
                if (!p)
                {
                    Verdict("lists=INVALID(spawn failed)");
                    return;
                }
                At(1000, [this, p]()
                {
                    std::set<uint32> const lava = Rolls(*p, LootTemplates_Fishing, 5667);
                    std::set<uint32> const sage = Rolls(*p, LootTemplates_Gameobject, 208311);
                    std::set<uint32> const eel = Rolls(*p, LootTemplates_Gameobject, 202780);
                    Verdict(Judge("lava", lava == std::set<uint32>({ 6297, 62512, 3857, 62065, 52325 }), List(lava)) +
                            " | " + Judge("sagefish", sage.count(53072) && sage.count(52985) && !sage.count(45190) &&
                                          !sage.count(45199), List(sage)) +
                            " | " + Judge("eel", eel.count(53070) && eel.count(52985), List(eel)));
                });
            }

        private:
            static std::set<uint32> Rolls(Player& p, LootStore const& store, uint32 entry)
            {
                std::set<uint32> seen;
                for (uint32 i = 0; i < 1000; ++i)
                {
                    Loot loot(&p);
                    loot.FillLoot(entry, store, &p, true, true);
                    for (LootItem const& item : loot.items)
                    {
                        // the tome and the turtle come too seldom to count on
                        if (item.itemid != 22739 && item.itemid != 46109)
                        {
                            seen.insert(item.itemid);
                        }
                    }
                }
                return seen;
            }

            static std::string List(std::set<uint32> const& items)
            {
                std::string out;
                for (uint32 item : items)
                {
                    out += " " + Num(item);
                }
                return out;
            }
        };

        /// 4705: of a coast's season fish the Summer Bass comes up in summer alone and the Winter Squid in winter alone:
        /// both seasons are tried, whichever the day of the run is in.
        class SummerFish : public FishingScenario
        {
        public:
            SummerFish() : FishingScenario("fishing-summer-bass-in-summer", 4705) {}

            void Prepare() override
            {
                Player* p = Angler(PN, 1);
                if (!p)
                {
                    Verdict("season=INVALID(spawn failed)");
                    return;
                }
                At(1000, [this, p]()
                {
                    bool const wasWinter = sGameEventMgr.IsActiveEvent(kWinter);
                    bool const wasSummer = sGameEventMgr.IsActiveEvent(kSummer);
                    Season(kWinter, kSummer);
                    std::string const winter = Catches(*p, "winter", kSquid, kBass);
                    Season(kSummer, kWinter);
                    std::string const summer = Catches(*p, "summer", kBass, kSquid);
                    Set(kWinter, wasWinter);
                    Set(kSummer, wasSummer);
                    Verdict(winter + " | " + summer);
                });
            }

        private:
            static uint16 const kWinter = 64;
            static uint16 const kSummer = 65;
            static uint32 const kSquid = 13755;
            static uint32 const kBass = 13756;
            static uint32 const kEvening = 4;           ///< what a coast gives from 18:00 to midnight

            static void Set(uint16 event, bool on)
            {
                if (sGameEventMgr.IsActiveEvent(event) != on)
                {
                    on ? sGameEventScheduler.StartEvent(event) : sGameEventScheduler.StopEvent(event);
                }
            }

            static void Season(uint16 on, uint16 off)
            {
                Set(off, false);
                Set(on, true);
            }

            static std::string Catches(Player& p, char const* name, uint32 wanted, uint32 other)
            {
                uint32 right = 0, wrong = 0;
                for (uint32 i = 0; i < 2000; ++i)
                {
                    Loot loot(&p);
                    loot.FillLoot(kEvening, LootTemplates_Reference, &p, true, true);
                    for (LootItem const& item : loot.items)
                    {
                        if (item.AllowedForPlayer(&p, &p))
                        {
                            right += item.itemid == wanted ? 1 : 0;
                            wrong += item.itemid == other ? 1 : 0;
                        }
                    }
                }
                return Judge(name, right && !wrong, Num(right) + " of the season, " + Num(wrong) + " of the other");
            }
        };

        /// 4706: a cast as the client sends it: the bobber bites in time, is used, and the catch stands in the window.
        class ClientCast : public FishingScenario
        {
        public:
            ClientCast() : FishingScenario("fishing-cast-and-bobber", 4706) {}

            void Prepare() override
            {
                Player* p = Angler(UL_SHORE, 650, 700);
                if (!p)
                {
                    Verdict("cast=INVALID(spawn failed)");
                    return;
                }
                At(1000, [p]()
                {
                    SpellCastTargets targets;
                    targets.setUnitTarget(p);
                    WorldPacket packet(CMSG_CAST_SPELL, 64);
                    packet << uint8(1) << uint32(kFishing) << uint32(0) << uint8(0);
                    WriteCastTargets(packet, targets);
                    SpellHandlers::HandleCastSpell(*SessionOf(*p), packet);
                });
                At(2000, [this, p]()
                {
                    ObjectGuid const bobber = p->GetChannelObjectGuid();
                    GameObject* go = bobber ? GetMap()->GetGameObject(bobber) : NULL;
                    if (!go)
                    {
                        Verdict(Judge("cast", false, "no bobber"));
                        return;
                    }
                    int64 const wait = int64(go->GetRespawnTime()) - int64(WorldClock::NowUnix()) - 3;
                    if (wait > 0)
                    {
                        WorldClock::Step(uint32(wait) * IN_MILLISECONDS);
                    }
                });
                At(3000, [this, p]()
                {
                    ObjectGuid const bobber = p->GetChannelObjectGuid();
                    if (!bobber)
                    {
                        Verdict(Judge("cast", false, "the channel ended"));
                        return;
                    }
                    WorldPacket packet(CMSG_GAMEOBJ_USE, 8);
                    packet << bobber;
                    SpellHandlers::HandleGameObjectUse(*SessionOf(*p), packet);
                    bool const open = p->GetLootGuid() == bobber;
                    if (open)
                    {
                        p->GetSession()->DoLootRelease(bobber);
                    }
                    Verdict(Judge("cast", open, "window " + Num(open)));
                });
            }
        };

        /// 4707: the pools of the harness map are linked sets: a set has 30 to 50 percent of its spots up, holds that
        /// many over many pools emptied, and none of the map's spots stands alone beside it.
        class LinkedSets : public FishingScenario
        {
        public:
            LinkedSets() : FishingScenario("fishing-pools-in-linked-sets", 4707) {}

            void Prepare() override
            {
                At(500, [this]()
                {
                    MapPersistentState& state = *GetMap()->GetPersistentState();
                    SpawnedPoolData& up = state.GetSpawnedPoolData();
                    uint32 sets = 0, outside = 0, shortAfter = 0, emptied = 0;
                    for (uint32 id = 1; id < sPoolMgr.GetPoolTemplates().size() && id < 65536; ++id)
                    {
                        uint16 const mother = uint16(id);
                        std::vector<uint16> const spots = Spots(mother);
                        if (spots.size() < 5)
                        {
                            continue;
                        }
                        ++sets;
                        uint32 const limit = sPoolMgr.GetPoolTemplate(mother).MaxLimit;
                        outside += limit * 100 < spots.size() * 30 || limit * 100 > spots.size() * 50 ? 1 : 0;
                        for (uint32 i = 0; i < 20; ++i)
                        {
                            for (uint16 spot : spots)
                            {
                                uint32 const guid = up.IsSpawnedObject<Pool>(spot) ? UpAt(up, spot) : 0;
                                if (guid)
                                {
                                    sPoolSpawner.UpdatePool<GameObject>(state, spot, guid);
                                    ++emptied;
                                    break;
                                }
                            }
                        }
                        shortAfter += up.GetSpawnedObjects(mother) != limit ? 1 : 0;
                    }
                    Verdict(Judge("sets", sets >= 10 && !outside && emptied, Num(sets) + " sets, " + Num(outside) +
                                  " outside 30 to 50 percent") + " | " +
                            Judge("held", !shortAfter, Num(shortAfter) + " short after " + Num(emptied) + " emptied"));
                });
            }

        private:
            /// The spots of a set of fishing pools on this map: child pools of one up whose members are all pools of
            /// fish. Empty for every other pool.
            std::vector<uint16> Spots(uint16 mother) const
            {
                std::vector<uint16> spots;
                MapEntry const* map = sPoolMgr.GetPoolTemplate(mother).mapEntry;
                if (!map || map->ID != GetMap()->GetId())
                {
                    return spots;
                }
                for (PoolObject const& child : sPoolMgr.GetPoolPools(mother).GetEqualChanced())
                {
                    uint16 const pool = uint16(child.guid);
                    auto const& members = sPoolMgr.GetPoolGameObjects(pool).GetEqualChanced();
                    if (members.empty())
                    {
                        return std::vector<uint16>();               // pools of pools, or of creatures
                    }
                    for (PoolObject const& member : members)
                    {
                        GameObjectData const* data = sObjectMgr.GetGOData(member.guid);
                        GameObjectInfo const* info = data ? ObjectMgr::GetGameObjectInfo(data->id) : NULL;
                        if (!info || info->type != GAMEOBJECT_TYPE_FISHINGHOLE)
                        {
                            return std::vector<uint16>();
                        }
                    }
                    spots.push_back(pool);
                }
                return spots;
            }

            /// The pool of fish up at a spot, 0 for none.
            static uint32 UpAt(SpawnedPoolData const& up, uint16 spot)
            {
                for (PoolObject const& member : sPoolMgr.GetPoolGameObjects(spot).GetEqualChanced())
                {
                    if (up.IsSpawnedObject<GameObject>(member.guid))
                    {
                        return member.guid;
                    }
                }
                return 0;
            }
        };

        /// 4708: with five steady fishers in the zone an emptied pool of fish waits 240 of its 600 seconds.
        class CrowdOfFishers : public FishingScenario
        {
        public:
            CrowdOfFishers() : FishingScenario("fishing-steady-crowd-shortens-pools", 4708) {}

            void Prepare() override
            {
                GetMap()->Gathering().Clear();
                auto players = std::make_shared<std::vector<Player*>>();
                for (uint32 i = 0; i < 5; ++i)
                {
                    float const x = PN.x + 1.5f * i;
                    Player* p = SpawnPlayer(x, PN.y, Ground(x, PN.y, PN.z), 0.0f);
                    if (!p)
                    {
                        Verdict("crowd=INVALID(spawn failed)");
                        return;
                    }
                    players->push_back(p);
                }
                auto pools = std::make_shared<std::vector<Taken>>();
                auto round = [this, players, pools]()
                {
                    for (Player* p : *players)
                    {
                        pools->push_back(EmptyPool(*p));
                    }
                };
                auto drop = [this, pools]()
                {
                    for (Taken const& pool : *pools)
                    {
                        Left(pool);
                    }
                    pools->clear();
                };
                At(500, round);
                At(1000, [drop]() { drop(); WorldClock::Step(6 * MINUTE * IN_MILLISECONDS); });
                At(1500, round);
                At(2000, drop);
                At(2500, round);
                At(3000, [this, pools]()
                {
                    bool all = true;
                    std::string seen;
                    for (Taken const& pool : *pools)
                    {
                        int64 const left = Left(pool);
                        all = all && left >= 237 && left <= 241;
                        seen += " " + Num(left);
                    }
                    Verdict(Judge("crowd", all && !pools->empty(), "waits" + seen));
                });
            }

        private:
            struct Taken
            {
                ObjectGuid node;
                uint32 guid = 0;
            };

            /// A new pool of fish at the player's feet, its delay 600 s, fished empty by him.
            Taken EmptyPool(Player& p)
            {
                while (sObjectMgr.GetGOData(m_next))
                {
                    ++m_next;
                }
                Taken taken;
                taken.guid = m_next++;
                GameObjectData& data = sObjectMgr.NewGOData(taken.guid);
                data = GameObjectData();
                data.id = kSchool;
                data.mapid = GetMap()->GetId();
                data.phaseMask = 1;
                data.posX = p.Where().X();
                data.posY = p.Where().Y();
                data.posZ = p.Where().Z();
                data.spawntimesecs = 600;
                data.animprogress = 100;
                data.go_state = GO_STATE_READY;
                data.spawnMask = 1;

                GameObject* pool = new GameObject;
                if (!pool->LoadFromDB(taken.guid, GetMap()))
                {
                    delete pool;
                    return taken;
                }
                GetMap()->Add(pool);
                taken.node = pool->GetObjectGuid();
                for (uint32 cast = 0; cast < 20 && pool->getLootState() != GO_JUST_DEACTIVATED; ++cast)
                {
                    p.SendLoot(taken.node, LOOT_FISHINGHOLE);
                    pool->loot.clear();
                    p.GetSession()->DoLootRelease(taken.node);
                }
                return taken;
            }

            /// The seconds the emptied pool still waits, -1 when it waits for nothing; the pool is then removed.
            int64 Left(Taken const& taken)
            {
                GameObject* pool = taken.node ? GetMap()->GetGameObject(taken.node) : NULL;
                int64 const left = pool && pool->GetRespawnTime()
                                   ? int64(pool->GetRespawnTime() - WorldClock::NowUnix()) : -1;
                if (pool)
                {
                    pool->AddObjectToRemoveList();
                }
                GetMap()->GetPersistentState()->SaveGORespawnTime(taken.guid, 0);
                sObjectMgr.DeleteGOData(taken.guid);
                return left;
            }

            uint32 m_next = kFirstPoolGuid;
        };

        /// 4709: a pole and a lure add their fishing skill.
        class PoleAndLure : public FishingScenario
        {
        public:
            PoleAndLure() : FishingScenario("fishing-pole-and-lure", 4709) {}

            void Prepare() override
            {
                Player* p = Angler(PN, 100, 525, kStrongPole);
                if (!p)
                {
                    Verdict("lure=INVALID(spawn failed)");
                    return;
                }
                At(1000, [this, p]()
                {
                    m_pole = p->GetSkillValue(SKILL_FISHING);
                    Item* pole = p->GetInventoryMgr().GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_MAINHAND);
                    ItemPosCountVec dest;
                    if (!pole || p->CanStoreNewItem(NULL_BAG, NULL_SLOT, dest, kBauble, 1) != EQUIP_ERR_OK ||
                        !p->StoreNewItem(dest, kBauble, true))
                    {
                        Verdict("lure=INVALID(no pole or lure)");
                        return;
                    }
                    Spell* spell = new Spell(p, sSpellStore.LookupEntry(kBaubleSpell), true);
                    SpellCastTargets targets;
                    targets.setItemTarget(pole);
                    spell->SpellStart(&targets);
                });
                At(8000, [this, p]()
                {
                    uint32 const lured = p->GetSkillValue(SKILL_FISHING);
                    Verdict(Judge("pole", m_pole == 105, Num(m_pole)) + " | " +
                            Judge("lure", lured == 130, Num(lured)));
                });
            }

        private:
            uint32 m_pole = 0;
        };

        /// 4710: the list of Mount Hyjal holds no junk of its own: at the zone's 575 none comes up, and every cast
        /// brings one catch. So does every roll of an old list that gave items beside the fish (the Swamp of Sorrows,
        /// Duskwood, Stormwind) and of one that could give nothing (the Ruby Sanctum).
        class CleanedList : public FishingScenario
        {
        public:
            CleanedList() : FishingScenario("fishing-no-junk-left-in-a-zone-list", 4710) {}

            void Prepare() override
            {
                Player* p = Angler(HYJAL, 575, 700);
                if (!p)
                {
                    Verdict("clean=INVALID(spawn failed) | one=INVALID(spawn failed) | lists=INVALID(spawn failed)");
                    return;
                }
                At(1000, [this, p]()
                {
                    Haul const haul = Fish(*p, 600);
                    Verdict(Junk("clean", haul, 0, 0) + " | " +
                            Judge("one", haul.single == haul.casts, "one catch in " + Num(haul.single) + " of " +
                                  Num(haul.casts)) + " | " + Lists(*p));
                });
            }

        private:
            static std::string Lists(Player& p)
            {
                bool all = true;
                std::string seen;
                for (uint32 list : { 8, 10, 1519, 4987 })
                {
                    uint32 single = 0;
                    for (uint32 i = 0; i < 1000; ++i)
                    {
                        Loot loot(&p);
                        loot.FillLoot(list, LootTemplates_Fishing, &p, true, true);
                        uint32 catches = 0;
                        for (LootItem const& item : loot.items)
                        {
                            catches += item.AllowedForPlayer(&p, &p) ? 1 : 0;
                        }
                        single += catches == 1 ? 1 : 0;
                    }
                    all = all && single == 1000;
                    seen += (seen.empty() ? "" : ", ") + Num(list) + ": " + Num(single);
                }
                return Judge("lists", all, "one catch of 1000 in " + seen);
            }
        };

        /// 4711: Ashenvale's sea gives Albacore, Blackmouth and Snapper, its inland water Catfish and Mud Snapper.
        class OldZoneWaters : public FishingScenario
        {
        public:
            OldZoneWaters() : FishingScenario("fishing-ashenvale-sea-and-inland", 4711) {}

            void Prepare() override
            {
                Player* sea = Angler(AV_SEA, 525);
                Player* inland = Angler(AV_INLAND, 525);
                if (!sea || !inland)
                {
                    Verdict("waters=INVALID(spawn failed)");
                    return;
                }
                At(1000, [this, sea, inland]()
                {
                    Haul const atSea = Fish(*sea, 300);
                    Haul const atLand = Fish(*inland, 300);
                    Verdict(Judge("sea", Holds(atSea, { 6361, 6358, 6359 }, { 6308, 6289 }), atSea.Seen()) + " | " +
                            Judge("inland", Holds(atLand, { 6308, 6289 }, { 6361, 6358, 6359 }), atLand.Seen()));
                });
            }

        private:
            /// Every fish of `wanted` came up and none of `other`.
            static bool Holds(Haul const& haul, std::set<uint32> const& wanted, std::set<uint32> const& other)
            {
                for (uint32 item : wanted)
                {
                    if (!haul.items.count(item))
                    {
                        return false;
                    }
                }
                for (uint32 item : other)
                {
                    if (haul.items.count(item))
                    {
                        return false;
                    }
                }
                return true;
            }
        };
    }

    void RegisterProfessionFishingScenarios(Runner& r)
    {
        r.Register(new JunkBySkill());
        r.Register(new CatchesAPoint());
        r.Register(new ZoneThatHadNoSkill());
        r.Register(new SeaAndInland());
        r.Register(new CatchLists());
        r.Register(new SummerFish());
        r.Register(new ClientCast());
        r.Register(new LinkedSets());
        r.Register(new CrowdOfFishers());
        r.Register(new PoleAndLure());
        r.Register(new CleanedList());
        r.Register(new OldZoneWaters());
    }
}
