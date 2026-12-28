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

#include "Harness/scenarios/druid/DruidScenarioHelpers.h"
#include "entities/creature/Creature.h"
#include "maps/grid/CellImpl.h"
#include "maps/grid/GridNotifiers.h"
#include "maps/grid/GridNotifiersImpl.h"

#include <algorithm>
#include <list>
#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosDruidWildMushroom.cpp
 * @brief Wild Mushroom: what a cast grows, how many stand, who sees them (2427); their detonation, its range, and
 * that creatures leave them alone (2428).
 */

namespace Harness
{
    namespace
    {
        /// What both Wild Mushroom scenarios read: the creatures 47649 a druid summoned, and their removal.
        class DruidMushroomScenario : public DruidProofScenario
        {
        public:
            DruidMushroomScenario(char const* name, int order, char const* ownCategory)
                : DruidProofScenario(name, order, ownCategory) {}

        protected:
            static constexpr uint32 kWildMushroom = 88747;
            static constexpr uint32 kDetonate = 88751;
            static constexpr uint32 kBlast = 78777;
            static constexpr uint32 kSuicide = 92853;
            static constexpr uint32 kSuicideKill = 51744;
            static constexpr uint32 kMushroom = 47649;
            static constexpr float kSearchYards = 100.0f;

            std::vector<uint32> KitSpells() const override { return { kWildMushroom, kDetonate }; }

            std::vector<SpellPrint> Prints() const override
            {
                return DruidPrints({
// 88747: 72 fields, fnv 6850baf3
{ 88747, { { "eff0.present", 1 }, { "eff0.Effect", 28 }, { "eff0.EffectBasePoints", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 47649 }, { "eff0.EffectMiscValue_1", 3069 }, { "eff0.ImplicitTarget_0", 87 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 5 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.EffectBasePoints", 6 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectIndex", 2 } } },
// 88751: 26 fields, fnv 1b2f1172
{ 88751, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 78777: 26 fields, fnv ee360cdb
{ 78777, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1058696017 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_1", 29 }, { "eff0.ImplicitTarget_0", 87 }, { "eff0.ImplicitTarget_1", 16 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 92853: 26 fields, fnv 6ffc35f9
{ 92853, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 23 }, { "eff0.EffectAuraPeriod", 1500 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 51744 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 51744: 26 fields, fnv c780279a
{ 51744, { { "eff0.present", 1 }, { "eff0.Effect", 1 }, { "eff0.EffectAmplitude", 1065353216 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                });
            }

            /// `caster` casts Wild Mushroom, triggered, at the point.
            void Plant(Player& caster, float x, float y)
            {
                caster.CastSpell(x, y, Ground(x, y, P0.z), kWildMushroom, true);
            }

            /// The living mushrooms `druid` summoned, in the order they were made.
            static std::vector<Creature*> MushroomsOf(Player& druid)
            {
                std::list<Creature*> found;
                MaNGOS::AllCreaturesOfEntryInRangeCheck check(&druid, kMushroom, kSearchYards);
                MaNGOS::CreatureListSearcher<MaNGOS::AllCreaturesOfEntryInRangeCheck> searcher(found, check);
                Cell::VisitAllObjects(&druid, searcher, kSearchYards);
                std::vector<Creature*> mushrooms;
                for (Creature* creature : found)
                {
                    if (creature->IsAlive() && creature->GetSummonerGuid() == druid.GetObjectGuid())
                    {
                        mushrooms.push_back(creature);
                    }
                }
                std::sort(mushrooms.begin(), mushrooms.end(), [](Creature const* left, Creature const* right)
                {
                    return left->GetGUIDLow() < right->GetGUIDLow();
                });
                return mushrooms;
            }

            static void Clear(Player& druid)
            {
                for (Creature* mushroom : MushroomsOf(druid))
                {
                    mushroom->ForcedDespawn();
                }
            }

            /// The player the scenario spawned under `guid`; NULL when it is none of them.
            Player* Spawned(ObjectGuid const& guid)
            {
                for (OwnedPlayer const& spawned : SpawnedPlayers())
                {
                    if (spawned.guid == guid)
                    {
                        return spawned.player;
                    }
                }
                return NULL;
            }
        };

        /**
         * S2427 `druid-wild-mushroom`: the druid casts Wild Mushroom (88747, triggered) at four spots ten yards around
         * him, the second 7 s after the first; then he dies. A hostile mage, a mage of his group and a friendly mage of
         * no group stand by.
         *
         * `count=<after each cast>,first=<gone|stands>,health=<n>,druid=<at 5 s>/<at 7 s>,mate=<..>/<..>,
         * stranger=<..>/<..>,enemy=<..>/<..>,dead=<n>`: the mushrooms standing, whether any of the first cast still
         * stands after the fourth, a first mushroom's maximum health, whether the druid and each mage see it, and the
         * mushrooms standing 1 s after his death. OK at `count=1/2/3/3,first=gone,health=5,druid=yes/yes,mate=yes/yes,
         * stranger=yes/no,enemy=yes/no,dead=0`: the client's text, one mushroom a cast, "Only 3 Mushrooms can be placed
         * at one time", "After 6 sec, the Mushroom will become invisible", 5 health; that his group still sees them and
         * that his death takes them is the project's decision. BUG where the value 3 is read as a count and nothing
         * hides them.
         */
        class DruidWildMushroom : public DruidMushroomScenario
        {
        public:
            DruidWildMushroom() : DruidMushroomScenario("druid-wild-mushroom", 2427, "wildMushroom") {}

        protected:
            /// The last step kills him.
            bool Dies() const override { return true; }

            std::vector<Step> Steps() const override
            {
                return { WaitRead(7000, 5000), WaitRead(2500, 1000), WaitRead(2500, 1000),
                         WaitRead(2500, 1000), WaitRead(2500, 1000) };
            }

            void AfterStage(Player& p) override
            {
                DruidMushroomScenario::AfterStage(p);
                m_first.clear();
                float const y = P0.y + kSpot + 2.0f;
                Player* mage = SpawnPlayer(P0.x + kSpot, y, Ground(P0.x + kSpot, y, P0.z), PlayerFacing(), CLASS_MAGE);
                m_enemy = mage ? mage->GetObjectGuid() : ObjectGuid();
                if (mage)
                {
                    mage->setFaction(kHostileCasterFaction);
                }
                Player* mate = FriendCaster(CLASS_MAGE);
                m_mate = mate ? mate->GetObjectGuid() : ObjectGuid();
                Player* stranger = SpawnPlayer(P0.x - kSpot, y, Ground(P0.x - kSpot, y, P0.z), PlayerFacing(),
                                               CLASS_MAGE);
                m_stranger = stranger ? stranger->GetObjectGuid() : ObjectGuid();
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (!p || !Spawned(m_enemy) || !Spawned(m_mate) || !Spawned(m_stranger) || !Mark(st, k, atRead))
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                float const spot[4][2] = { { kSpot, 0.0f }, { 0.0f, kSpot }, { -kSpot, 0.0f }, { 0.0f, -kSpot } };
                if (!atRead)
                {
                    if (k == 4)
                    {
                        p->SetHealth(0);
                        p->SetDeathState(JUST_DIED);
                        return;
                    }
                    if (k == 1)
                    {
                        ReadSight(reads, *p);
                    }
                    Plant(*p, P0.x + spot[k][0], P0.y + spot[k][1]);
                    return;
                }
                std::vector<Creature*> const standing = MushroomsOf(*p);
                reads["count"] = int64(standing.size());
                if (k == 0)
                {
                    for (Creature const* mushroom : standing)
                    {
                        m_first.push_back(mushroom->GetObjectGuid());
                    }
                    reads["health"] = standing.empty() ? -1 : int64(standing.front()->GetMaxHealth());
                    ReadSight(reads, *p);
                }
                if (k == 3)
                {
                    reads["first"] = 0;
                    for (Creature const* mushroom : standing)
                    {
                        if (std::find(m_first.begin(), m_first.end(), mushroom->GetObjectGuid()) != m_first.end())
                        {
                            reads["first"] = 1;
                        }
                    }
                }
                if (k == 4)
                {
                    Clear(*p);
                }
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, 5) || m_first.empty())
                {
                    return "INVALID(a step did not run, or the first cast grew nothing)";
                }
                std::vector<int64> counts;
                for (uint32 k = 0; k < 4; ++k)
                {
                    counts.push_back(Kept(st, k, "count"));
                }
                std::string const value = "count=" + Slashed(counts) +
                    ",first=" + (Kept(st, 3, "first") == 1 ? "stands" : "gone") +
                    ",health=" + std::to_string(Kept(st, 0, "health")) +
                    Sight(st, "druid") + Sight(st, "mate") + Sight(st, "stranger") + Sight(st, "enemy") +
                    ",dead=" + std::to_string(Kept(st, 4, "count"));
                bool const ok = value == "count=1/2/3/3,first=gone,health=5,druid=yes/yes,mate=yes/yes,"
                                         "stranger=yes/no,enemy=yes/no,dead=0";
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "one a cast, three at most, after 6 s seen by the druid and his group alone, gone at his death)";
            }

        private:
            static constexpr float kSpot = 10.0f;

            /// `,<who>=<at 5 s>/<at 7 s>`: whether that player saw the first mushroom.
            static std::string Sight(St const& st, char const* who)
            {
                return std::string(",") + who + "=" + Word(Kept(st, 0, who) == 1) + "/" + Word(Kept(st, 1, who) == 1);
            }

            /// Whether the druid and each of the mages see a mushroom of the first cast.
            void ReadSight(std::map<std::string, int64>& reads, Player& druid)
            {
                std::map<std::string, Player*> const viewers = { { "druid", &druid }, { "mate", Spawned(m_mate) },
                    { "stranger", Spawned(m_stranger) }, { "enemy", Spawned(m_enemy) } };
                for (std::pair<std::string const, Player*> const& viewer : viewers)
                {
                    reads[viewer.first] = 0;
                }
                for (Creature* mushroom : MushroomsOf(druid))
                {
                    if (!m_first.empty() && mushroom->GetObjectGuid() == m_first.front())
                    {
                        for (std::pair<std::string const, Player*> const& viewer : viewers)
                        {
                            reads[viewer.first] =
                                mushroom->IsVisibleForOrDetect(viewer.second, viewer.second, true) ? 1 : 0;
                        }
                    }
                }
            }

            ObjectGuid m_enemy;
            ObjectGuid m_mate;                  ///< of the druid's group
            ObjectGuid m_stranger;              ///< of his side, of no group
            std::vector<ObjectGuid> m_first;    ///< what the first cast grew
        };

        /**
         * S2428 `druid-wild-mushroom-detonate`: the druid casts two mushrooms at the Camel and one nine yards off it, a
         * second druid of his group one at the Camel (all 88747, triggered); 7.5 s later, when they are invisible, the
         * druid casts Wild Mushroom: Detonate (88751, triggered), the spell hit forced. Then he casts one 50 yards off
         * to one side and one 25 yards behind him; 7.5 s later a hostile creature with its own AI is put 12 yards
         * beyond the second (37 yards from him, out of its aggro range to him) and he detonates again.
         *
         * `hits=<n>,left=<n>,other=<n>,far=<stands|gone>,mob=<none|mushroom|other>`: the damage lines of 78777 the
         * druid dealt at the first detonation, and his mushrooms and the other druid's that stand 2 s later; 1 s after
         * the second, whether a mushroom out of the 40 yards of 88751 still stands, and whom the creature fights. OK at
         * `hits=2,left=0,other=1,far=stands,mob=none`: the client's text, all of his explode, each within 6 yards, the
         * button reaches 40 yards, and the creature does not go for a passive unit of a player. BUG where the button
         * does nothing: `hits=0,left=9,other=3,far=stands,mob=none` (`far` and `mob` hold there: nothing explodes,
         * and the creature is no enemy of a mushroom with no owner).
         */
        class DruidWildMushroomDetonate : public DruidMushroomScenario
        {
        public:
            DruidWildMushroomDetonate()
                : DruidMushroomScenario("druid-wild-mushroom-detonate", 2428, "wildMushroomDetonate") {}

        protected:
            std::vector<Step> Steps() const override
            {
                return { WaitRead(7500, 1000), WaitRead(3000, 2000), WaitRead(7500, 1000), WaitRead(2000, 1000) };
            }

            void AfterStage(Player& p) override
            {
                DruidMushroomScenario::AfterStage(p);
                Player* other = FriendCaster(CLASS_DRUID);
                m_other = other ? other->GetObjectGuid() : ObjectGuid();
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                Player* other = Spawned(m_other);
                if (!p || !other || !camel || !Mark(st, k, atRead))
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (!atRead && k == 0)
                {
                    float const x = camel->Where().X();
                    float const y = camel->Where().Y();
                    Plant(*p, x, y);
                    Plant(*p, x, y);
                    Plant(*p, x, y + kOffYards);
                    Plant(*other, x, y);
                }
                else if (!atRead && k == 1)
                {
                    DropForced();
                    ForceHits(*p);
                    m_from = m_rec.Packets().size();
                    p->CastSpell(p, kDetonate, true);
                    DropForced();
                }
                else if (!atRead && k == 2)
                {
                    Plant(*p, P0.x, P0.y - kFarYards);
                    Plant(*p, P0.x - kBehindYards, P0.y);
                }
                else if (!atRead)
                {
                    SpawnMob();
                    p->CastSpell(p, kDetonate, true);
                }
                else if (k == 1)
                {
                    reads["hits"] = int64(DamagesSince(m_rec, m_from, *p, kBlast).size());
                    reads["left"] = int64(MushroomsOf(*p).size());
                    reads["other"] = int64(MushroomsOf(*other).size());
                    Clear(*p);
                    Clear(*other);
                }
                else if (k == 3)
                {
                    ReadSecond(reads, *p);
                    Clear(*p);
                    GroupBreak(*p);
                }
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, 4) || Kept(st, 3, "staged") != 1)
                {
                    return "INVALID(a step did not run, there is no second druid, or the creature is no enemy)";
                }
                int64 const mob = Kept(st, 3, "mob");
                std::string const value = "hits=" + std::to_string(Kept(st, 1, "hits")) +
                                          ",left=" + std::to_string(Kept(st, 1, "left")) +
                                          ",other=" + std::to_string(Kept(st, 1, "other")) +
                                          ",far=" + (Kept(st, 3, "far") == 1 ? "stands" : "gone") +
                                          ",mob=" + (mob == 0 ? "none" : mob == 1 ? "mushroom" : "other");
                bool const ok = value == "hits=2,left=0,other=1,far=stands,mob=none";
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "all of his within 40 yards blow up and no other; a creature leaves a mushroom alone)";
            }

        private:
            static constexpr float kOffYards = 9.0f;
            static constexpr float kReachYards = 40.0f;     ///< the range of 88751
            static constexpr float kFarYards = 50.0f;
            static constexpr float kBehindYards = 25.0f;
            static constexpr float kMobYards = 12.0f;       ///< beyond the mushroom behind him

            /// A hostile Camel with the AI of its template, beyond the mushroom behind him.
            void SpawnMob()
            {
                float const x = P0.x - kBehindYards - kMobYards;
                Creature* mob = SpawnTarget(kCamel, 85, x, P0.y, Ground(x, P0.y, P0.z), PlayerFacing());
                if (!mob)
                {
                    return;
                }
                mob->setFaction(kHostileCasterFaction);
                mob->AIM_Initialize();
                m_mob = mob->GetObjectGuid();
            }

            /// `staged`: the creature would attack on sight (it sees the druid as an enemy); `mob`: 0 no victim, 1 a
            /// mushroom, 2 another; `far`: 1 when a mushroom out of reach stands.
            void ReadSecond(std::map<std::string, int64>& reads, Player& p)
            {
                Creature* mob = p.GetMap()->GetCreature(m_mob);
                reads["staged"] = mob && mob->CanInitiateAttack() && mob->IsHostileTo(&p) && mob->AI()->IsVisible(&p);
                Unit const* victim = mob ? mob->getVictim() : NULL;
                reads["mob"] = !victim ? 0 : victim->GetEntry() == kMushroom ? 1 : 2;
                reads["far"] = 0;
                for (Creature* mushroom : MushroomsOf(p))
                {
                    if (!p.Where().WithinDist(mushroom->Where(), kReachYards) && !mushroom->Auras().HasAura(kSuicide))
                    {
                        reads["far"] = 1;
                    }
                }
            }

            /// The spell hit rolls of up to three blasts forced to land.
            static void ForceHits(Player& p)
            {
                for (uint32 n = 0; n < 3; ++n)
                {
                    Force(p, Combat::ForcedRoll::MagicHit, Combat::ForcedOutcome::Hit);
                }
            }

            ObjectGuid m_other;
            ObjectGuid m_mob;
            size_t m_from = 0;                  ///< the packets before the detonation
        };
    }

    void RegisterDruidWildMushroomScenarios(Runner& r)
    {
        r.Register(new DruidWildMushroom());
        r.Register(new DruidWildMushroomDetonate());
    }
}
