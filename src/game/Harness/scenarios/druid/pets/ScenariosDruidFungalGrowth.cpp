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

#include <list>
#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosDruidFungalGrowth.cpp
 * @brief Fungal Growth: what a detonated Wild Mushroom leaves, whom it slows and for how long (2453), and what a
 * treant leaves that is killed or whose time runs out (2454).
 */

namespace Harness
{
    namespace
    {
        /// What both Fungal Growth scenarios read: the growths' creatures that stand around the druid.
        class DruidGrowthScenario : public DruidProofScenario
        {
        public:
            DruidGrowthScenario(char const* name, int order, char const* ownCategory)
                : DruidProofScenario(name, order, ownCategory) {}

        protected:
            static constexpr uint32 kForceOfNature = 33831;
            static constexpr uint32 kRank1 = 78788;
            static constexpr uint32 kRank2 = 78789;
            static constexpr float kSearchYards = 100.0f;

            /// The living creatures of `entry` around him.
            static std::vector<Creature*> Around(Player& p, uint32 entry)
            {
                std::list<Creature*> found;
                MaNGOS::AllCreaturesOfEntryInRangeCheck check(&p, entry, kSearchYards);
                MaNGOS::CreatureListSearcher<MaNGOS::AllCreaturesOfEntryInRangeCheck> searcher(found, check);
                Cell::VisitAllObjects(&p, searcher, kSearchYards);
                std::vector<Creature*> alive;
                for (Creature* creature : found)
                {
                    if (creature->IsAlive())
                    {
                        alive.push_back(creature);
                    }
                }
                return alive;
            }

            /// The growths of both ranks that stand.
            static int64 Growths(Player& p) { return int64(Around(p, 43497).size() + Around(p, 43484).size()); }
        };

        /**
         * S2453 `druid-fungal-growth`: a druid with Fungal Growth (78789) casts one mushroom (88747, triggered) 15 yards
         * behind him, with an idle Camel 7 yards from it, another 9.5 yards from it, and a hostile druid in Prowl 7 yards
         * from it; he detonates it (88751, the spell hit forced). Later he holds rank 1 (78788) in its place, casts two
         * mushrooms there and detonates both.
         *
         * `near=<the slow on the near Camel 2 s after>,far=<on the far one>,lasts=<20 when the near one is still slowed
         * 19 s after and no longer 24 s after; 0 when it never was; -1 otherwise>,combat=<the near Camel is in
         * combat>,rank1=<the slow with rank 1>,prowler=<the slow on the hostile druid>,stealth=<he keeps Prowl>,
         * grounds=<growths standing after the two mushrooms of rank 1>,
         * flagged=<he is flagged for PvP once the growth has slowed the hostile druid, who is flagged>`. OK at
         * `near=-50,far=0,lasts=20,combat=no,rank1=-25,prowler=-50,stealth=yes,grounds=2,flagged=yes`:
         * the client's text, "within 8 yards" slowed by 50% or 25% for 20 s, one growth a mushroom; it starts no combat
         * and shows no stealth. BUG where a mushroom leaves nothing:
         * `near=0,far=0,lasts=0,combat=no,rank1=0,prowler=0,stealth=yes,grounds=0,flagged=no`.
         */
        class DruidFungalGrowth : public DruidGrowthScenario
        {
        public:
            DruidFungalGrowth() : DruidGrowthScenario("druid-fungal-growth", 2453, "druidFungalGrowth") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return TreeTalents(kBalance, { kForceOfNature, kRank2 });
            }

            std::vector<uint32> KitSpells() const override { return { kWildMushroom, kDetonate }; }

            std::vector<Step> Steps() const override
            {
                return { WaitRead(2000, 1000), WaitRead(18000, 2000), WaitRead(4500, 1000), WaitRead(2000, 1000),
                         WaitRead(2000, 1000), WaitRead(3000, 2000) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return DruidPrints({
// 16814: 26 fields, fnv f84a7c16
{ 16814, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", -150 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 10 }, { "eff0.EffectSpellClassMask.Flags", 5 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 33831: 49 fields, fnv 01451981
{ 33831, { { "eff0.present", 1 }, { "eff0.Effect", 28 }, { "eff0.EffectBasePoints", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1964 }, { "eff0.EffectMiscValue_1", 3097 }, { "eff0.ImplicitTarget_0", 8 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRadiusIndex_0", 7 }, { "eff1.ImplicitTarget_0", 16 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 78788: 26 fields, fnv c584b6ef
{ 78788, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 25 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 256 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 78789: 26 fields, fnv 358434fb
{ 78789, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 256 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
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
// 81283: 26 fields, fnv 68d7ef9c
{ 81283, { { "eff0.present", 1 }, { "eff0.Effect", 28 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 43484 }, { "eff0.EffectMiscValue_1", 3001 }, { "eff0.ImplicitTarget_0", 87 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 81291: 26 fields, fnv 31d8354c
{ 81291, { { "eff0.present", 1 }, { "eff0.Effect", 28 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 43497 }, { "eff0.EffectMiscValue_1", 3001 }, { "eff0.ImplicitTarget_0", 87 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 81282: 26 fields, fnv 8b971e7f
{ 81282, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 23 }, { "eff0.EffectAuraPeriod", 1000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 81281 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 81289: 26 fields, fnv c1409174
{ 81289, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 23 }, { "eff0.EffectAuraPeriod", 1000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 81288 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 81281: 26 fields, fnv d3d0a160
{ 81281, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 13 }, { "eff0.EffectRadiusIndex_1", 8 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 15 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 81288: 26 fields, fnv 770657f0
{ 81288, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -25 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 13 }, { "eff0.EffectRadiusIndex_1", 8 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 15 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 768: 72 fields, fnv 1e7e342b
{ 768, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 36 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 77 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 17 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 23 }, { "eff2.EffectAuraPeriod", 5000 }, { "eff2.EffectBonusCoefficient", 1065353216 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 3025: 26 fields, fnv 1b2f1172
{ 3025, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 5215: 49 fields, fnv 80b832da
{ 5215, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 16 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRealPointsPerLevel", 1084227584 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 33 }, { "eff1.EffectBasePoints", -30 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (!p || !Mark(st, k, atRead))
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (!atRead && k == 0)
                {
                    Stage(*p);
                    Plant(*p);
                }
                else if (!atRead && (k == 1 || k == 5))
                {
                    Detonate(*p);
                }
                else if (!atRead && k == 4)
                {
                    p->Auras().RemoveAurasDueToSpell(kRank2);
                    p->CastSpell(p, kRank1, true);
                    Plant(*p);
                    Plant(*p);
                }
                else if (atRead && k == 0)
                {
                    Need(Near(*p) && Far(*p), "both Camels");
                    Need(Prowling(), "the prowler in Prowl");
                    Need(Spawned(m_prowler) && p->IsHostileTo(Spawned(m_prowler)), "the prowler hostile");
                    Need(!p->IsPvP(), "the druid unflagged");
                    Need(Around(*p, kMushroom).size() == 1, "one mushroom");
                }
                else if (atRead && k == 1)
                {
                    Creature* close = Near(*p);
                    Creature* distant = Far(*p);
                    reads["near"] = close ? Slow(*close) : 1;
                    reads["far"] = distant ? Slow(*distant) : 1;
                    reads["combat"] = close && close->IsInCombat() ? 1 : 0;
                    reads["stealth"] = Prowling() ? 1 : 0;
                    Player* prowler = Spawned(m_prowler);
                    reads["prowler"] = prowler ? Slow(*prowler) : 1;
                    reads["flagged"] = p->IsPvP() ? 1 : 0;
                }
                else if (atRead && (k == 2 || k == 3))
                {
                    Creature* close = Near(*p);
                    reads["near"] = close ? Slow(*close) : 1;
                }
                else if (atRead && k == 4)
                {
                    reads["mushrooms"] = int64(Around(*p, kMushroom).size());
                }
                else if (atRead && k == 5)
                {
                    Creature* close = Near(*p);
                    reads["near"] = close ? Slow(*close) : 1;
                    reads["grounds"] = Growths(*p);
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, 6))
                {
                    return "INVALID(a step did not run)";
                }
                Need(Kept(st, 4, "mushrooms") == 2, "two mushrooms of rank 1");
                if (!m_missed.empty())
                {
                    return "INVALID(did not hold:" + m_missed + ")";
                }
                bool const at19 = Kept(st, 2, "near") != 0;
                bool const at24 = Kept(st, 3, "near") != 0;
                int64 const lasts = at19 && !at24 ? 20 : !at19 && !at24 && Kept(st, 1, "near") == 0 ? 0 : -1;
                std::string const value = "near=" + std::to_string(Kept(st, 1, "near")) +
                                          ",far=" + std::to_string(Kept(st, 1, "far")) +
                                          ",lasts=" + std::to_string(lasts) +
                                          ",combat=" + Word(Kept(st, 1, "combat") == 1) +
                                          ",rank1=" + std::to_string(Kept(st, 5, "near")) +
                                          ",prowler=" + std::to_string(Kept(st, 1, "prowler")) +
                                          ",stealth=" + Word(Kept(st, 1, "stealth") == 1) +
                                          ",grounds=" + std::to_string(Kept(st, 5, "grounds")) +
                                          ",flagged=" + Word(Kept(st, 1, "flagged") == 1);
                bool const ok = value ==
                    "near=-50,far=0,lasts=20,combat=no,rank1=-25,prowler=-50,stealth=yes,grounds=2,flagged=yes";
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "each mushroom leaves 20 s of slow within 8 yards, with no combat and no stealth shown)";
            }

        private:
            static constexpr uint32 kWildMushroom = 88747;
            static constexpr uint32 kDetonate = 88751;
            static constexpr uint32 kMushroom = 47649;
            static constexpr uint32 kProwl = 5215;
            static constexpr uint32 kSlow50 = 81281;
            static constexpr uint32 kSlow25 = 81288;
            static constexpr float kBack = 15.0f;       ///< behind him, clear of the first Camel
            static constexpr float kNear = 7.0f;        ///< outside the blast's 6 yards, inside the growth's 8
            static constexpr float kFar = 9.5f;         ///< outside the growth's 8, inside the data's 10

            ObjectGuid m_near;
            ObjectGuid m_far;
            ObjectGuid m_prowler;
            mutable std::string m_missed;   ///< the parts of the stage that did not hold, each in brackets

            void Need(bool held, char const* part) const
            {
                if (!held)
                {
                    m_missed += std::string(" [") + part + "]";
                }
            }

            void Plant(Player& p)
            {
                float const x = P0.x - kBack;
                p.CastSpell(x, P0.y, Ground(x, P0.y, P0.z), kWildMushroom, true);
            }

            void Stage(Player& p)
            {
                float const x = P0.x - kBack;
                Creature* close = SpawnTarget(kCamel, 85, x, P0.y + kNear, Ground(x, P0.y + kNear, P0.z),
                                             PlayerFacing());
                Creature* distant = SpawnTarget(kCamel, 85, x, P0.y - kFar, Ground(x, P0.y - kFar, P0.z),
                                            PlayerFacing());
                m_near = close ? close->GetObjectGuid() : ObjectGuid();
                m_far = distant ? distant->GetObjectGuid() : ObjectGuid();
                float const behind = x - kNear;
                Player* prowler = SpawnPlayer(behind, P0.y, Ground(behind, P0.y, P0.z), PlayerFacing(), CLASS_DRUID);
                m_prowler = prowler ? prowler->GetObjectGuid() : ObjectGuid();
                if (prowler)
                {
                    prowler->SetLevel(85);
                    prowler->InitStatsForLevel(true);
                    p.SetFFAPvP(true);
                    prowler->SetFFAPvP(true);
                    prowler->UpdatePvP(true, true);
                    // the flag the growth must put on him is not on him yet, wherever he stands
                    p.UpdatePvP(false, true);
                    EnterForm(*prowler, kCat);
                    prowler->CastSpell(prowler, kProwl, true);
                }
            }

            void Detonate(Player& p)
            {
                DropForced();
                for (uint32 n = 0; n < 2; ++n)
                {
                    Force(p, Combat::ForcedRoll::MagicHit, Combat::ForcedOutcome::Hit);
                }
                ReadyAgain(p, kDetonate);
                p.CastSpell(&p, kDetonate, true);
                DropForced();
            }

            Creature* Near(Player& p) const { return p.GetMap()->GetCreature(m_near); }
            Creature* Far(Player& p) const { return p.GetMap()->GetCreature(m_far); }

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

            bool Prowling()
            {
                Player* prowler = Spawned(m_prowler);
                return prowler && prowler->Auras().HasAura(kProwl);
            }

            /// The percent of the growth's slow on `unit`, 0 when it holds none.
            static int64 Slow(Unit const& unit)
            {
                for (uint32 spell : { kSlow50, kSlow25 })
                {
                    if (unit.Auras().HasAura(spell))
                    {
                        return AmountOf(unit, spell, EFFECT_INDEX_0);
                    }
                }
                return 0;
            }
        };

        /**
         * S2454 `druid-fungal-treants`: a druid with Fungal Growth (78789) casts Force of Nature (33831, triggered) and
         * one treant is killed by the Camel's damage. When that growth is gone he casts it anew and lets the treants'
         * time run out.
         *
         * `died=<growths 2 s after the kill>,ended=<growths after the second summon's time ran out>`. OK at
         * `died=1,ended=0`: the client's text, "When your Treants die", and a treant whose time runs out has not died.
         * BUG where a treant leaves nothing: `died=0,ended=0`.
         */
        class DruidFungalTreants : public DruidGrowthScenario
        {
        public:
            DruidFungalTreants() : DruidGrowthScenario("druid-fungal-treants", 2454, "druidFungalTreants") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return TreeTalents(kBalance, { kForceOfNature, kRank2 });
            }

            std::vector<Step> Steps() const override
            {
                return { WaitRead(2000, 1000), WaitRead(24000, 2000), WaitRead(34000, 33000) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return DruidPrints({
// 16814: 26 fields, fnv f84a7c16
{ 16814, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", -150 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 10 }, { "eff0.EffectSpellClassMask.Flags", 5 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 33831: 49 fields, fnv 01451981
{ 33831, { { "eff0.present", 1 }, { "eff0.Effect", 28 }, { "eff0.EffectBasePoints", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1964 }, { "eff0.EffectMiscValue_1", 3097 }, { "eff0.ImplicitTarget_0", 8 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRadiusIndex_0", 7 }, { "eff1.ImplicitTarget_0", 16 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 78788: 26 fields, fnv c584b6ef
{ 78788, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 25 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 256 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 78789: 26 fields, fnv 358434fb
{ 78789, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 256 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 81283: 26 fields, fnv 68d7ef9c
{ 81283, { { "eff0.present", 1 }, { "eff0.Effect", 28 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 43484 }, { "eff0.EffectMiscValue_1", 3001 }, { "eff0.ImplicitTarget_0", 87 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 81291: 26 fields, fnv 31d8354c
{ 81291, { { "eff0.present", 1 }, { "eff0.Effect", 28 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 43497 }, { "eff0.EffectMiscValue_1", 3001 }, { "eff0.ImplicitTarget_0", 87 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 81282: 26 fields, fnv 8b971e7f
{ 81282, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 23 }, { "eff0.EffectAuraPeriod", 1000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 81281 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 81289: 26 fields, fnv c1409174
{ 81289, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 23 }, { "eff0.EffectAuraPeriod", 1000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 81288 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 81281: 26 fields, fnv d3d0a160
{ 81281, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 13 }, { "eff0.EffectRadiusIndex_1", 8 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 15 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 81288: 26 fields, fnv 770657f0
{ 81288, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -25 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 13 }, { "eff0.EffectRadiusIndex_1", 8 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 15 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (!p || !camel || !Mark(st, k, atRead))
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (!atRead && (k == 0 || k == 2))
                {
                    ReadyAgain(*p, kForceOfNature);
                    float const x = P0.x - kBack;
                    p->CastSpell(x, P0.y, Ground(x, P0.y, P0.z), kForceOfNature, true);
                    if (k == 2)
                    {
                        reads["treants"] = int64(Treants(*p).size());
                    }
                }
                else if (!atRead && k == 1)
                {
                    std::vector<Creature*> const treants = Treants(*p);
                    reads["treants"] = int64(treants.size());
                    if (!treants.empty())
                    {
                        Creature* treant = treants.front();
                        camel->Combat().DealDamage(treant, treant->GetHealth(), NULL, DIRECT_DAMAGE,
                                                   SPELL_SCHOOL_MASK_NORMAL, NULL, false);
                    }
                }
                else if (atRead && k == 1)
                {
                    reads["growths"] = Growths(*p);
                }
                else if (atRead && k == 2)
                {
                    reads["growths"] = Growths(*p);
                    reads["left"] = int64(Treants(*p).size());
                    m_rec.Note("treants standing after their time: " + std::to_string(Treants(*p).size()));
                }
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, 3) || Kept(st, 1, "treants") < 1 || Kept(st, 2, "treants") < 1 ||
                    Kept(st, 2, "left") != 0)
                {
                    return "INVALID(a step did not run, no treant was summoned, or one outlived its time)";
                }
                std::string const value = "died=" + std::to_string(Kept(st, 1, "growths")) +
                                          ",ended=" + std::to_string(Kept(st, 2, "growths"));
                bool const ok = value == "died=1,ended=0";
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "a treant that dies leaves a growth, one whose time runs out leaves none)";
            }

        private:
            static constexpr uint32 kTreant = 1964;
            static constexpr float kBack = 15.0f;

            /// The living treants he owns.
            static std::vector<Creature*> Treants(Player& p)
            {
                std::vector<Creature*> treants;
                for (Creature* creature : Around(p, kTreant))
                {
                    if (creature->GetOwnerGuid() == p.GetObjectGuid())
                    {
                        treants.push_back(creature);
                    }
                }
                return treants;
            }
        };
    }

    void RegisterDruidFungalGrowthScenarios(Runner& r)
    {
        r.Register(new DruidFungalGrowth());
        r.Register(new DruidFungalTreants());
    }
}
