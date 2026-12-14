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

#include "scenarios/warrior/WarriorScenarioHelpers.h"

#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosWarriorBlitz.cpp
 * @brief The scenario of Blitz: the rage and the stunned targets of Charge with no rank, rank 1 and rank 2 (1880).
 */

namespace Harness
{
    using namespace WarriorScenarios;

    namespace
    {
        /// The fingerprints of what the Arms staging puts on him (Mortal Strike 12294, Anger Management 12296,
        /// Two-Handed
        /// Weapon Specialization 12712, Strikes of Opportunity 76838), of Blitz (80977, 80976), of Charge (100) and the
        /// spells it
        /// casts, Charge Stun (7922), Charge Rage Bonus (109128) and the old rage energize (34846), as prints.py writes
        /// them from
        /// the client data; the base prints come from WarriorPrints.
        std::vector<SpellPrint> const& BlitzPrints()
        {
            static std::vector<SpellPrint> const prints = WarriorPrints(
            {
// 12294: 72 fields, fnv eec36ce5
{ 12294, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 118 }, { "eff0.EffectBasePoints", -25 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 121 }, { "eff1.EffectBasePoints", 94 }, { "eff1.EffectBonusCoefficient", 1065353216 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 31 }, { "eff2.EffectBasePoints", 80 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectRealPointsPerLevel", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 12296: 49 fields, fnv 619c298e
{ 12296, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 85 }, { "eff0.EffectBasePoints", 17 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 213 }, { "eff1.EffectBasePoints", 25 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 12712: 26 fields, fnv c15687bd
{ 12712, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 12 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 76838: 49 fields, fnv d9a90c41
{ 76838, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBonusCoefficient", 1074580685 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 68988035072 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 220 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 80977: 49 fields, fnv 9d454427
{ 80977, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 17 }, { "eff0.EffectSpellClassMask.Flags", 16777216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", 100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 12 }, { "eff1.EffectSpellClassMask.Flags", 1 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 80976: 49 fields, fnv 61b68814
{ 80976, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 17 }, { "eff0.EffectSpellClassMask.Flags", 16777216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", 50 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 12 }, { "eff1.EffectSpellClassMask.Flags", 1 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 100: 49 fields, fnv e3496402
{ 100, { { "eff0.present", 1 }, { "eff0.Effect", 96 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 3 }, { "eff1.EffectBasePoints", 150 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRadiusIndex_0", 36 }, { "eff1.EffectRadiusIndex_1", 36 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 7922: 26 fields, fnv 4fd159da
{ 7922, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 12 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectChainTargets", 1 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 109128: 49 fields, fnv bf83a848
{ 109128, { { "eff0.present", 1 }, { "eff0.Effect", 30 }, { "eff0.EffectBasePoints", 150 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 94 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 34846: 26 fields, fnv 17b30654
{ 34846, { { "eff0.present", 1 }, { "eff0.Effect", 30 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /**
         * S1880 `warrior-blitz`: a level 85 human warrior in Battle Stance, Blitz rank 2 staged by its talent (a tier 0
         * talent), and nine level 81 Camels in three clusters of three, three yards apart inside a cluster (the stun's
         * jump reaches its own cluster), the first cluster 20 yards ahead of him, the second 20 yards to its side and
         * the third
         * 20 yards beyond the second: each Charge starts 20 yards from the cluster it charges (Charge's range is 8 to
         * 25
         * yards) and ends next to it, which is 20 yards from the next. The Camels are level 81 so that Charge Stun, a
         * magic
         * spell, cannot miss (1814's reasoning). Three Charges at the first Camel of each cluster, his combat and the
         * Camels'
         * ended by call before each, his Charge cooldown taken off, rage 0, the cast through the cast handler's calls:
         *  1. no Blitz (rank 2 taken off him by call);
         *  2. Blitz rank 1 (80976) put on him by call, he its caster: its effect 1 raises Charge's second effect by 50,
         *  its
         *     effect 0 gives the stun one more target;
         *  3. Blitz rank 2 (80977) in place of rank 1: +100 and two more targets.
         * Charge casts Charge Rage Bonus (109128) with its second effect's value (150, 200, 250 in the data and with
         * the
         * ranks), and Charge Stun (7922) at the target and its jumps. Retail (the retail 4.3.4 sniff, build 15595,
         * 2012-05-28,
         * packets 35807, 20491, 39043): 83 energizes of 109128, 28 of 150, 26 of 200 and 29 of 250.
         *
         * `blitz`: `rage=<energize amount of 109128 with no rank>/<rank 1>/<rank 2>,stunned=<Camels holding 7922 in
         * each
         * charge>/../..`. OK at `rage=150/200/250,stunned=1/2/3` on the head. Master reads
         * `rage=150/150/150,stunned=1/2/3`
         * (BUG on the rage): Charge casts 109128 with no base points, so its own 150. The jump radius of 7922 is the
         * engine's.
         */
        class WarriorBlitz : public WarriorProofScenario
        {
        public:
            WarriorBlitz() : WarriorProofScenario("warrior-blitz", 1880, "blitz") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override { return ArmsTalents({ kBlitzRank2 }); }
            std::vector<uint32> KitSpells() const override { return { kCharge }; }
            float TargetDistance() const override { return kClusterYards; }
            uint32 TargetLevel() const override { return kCamelLevel; }

            std::vector<std::pair<float, float> > ExtraTargets() const override
            {
                // (yards ahead of the first Camel, yards to its side): the first cluster's other two, then the second
                // and the third
                return { { 0.0f, 3.0f }, { 0.0f, -3.0f },
                         { 0.0f, kClusterYards }, { 0.0f, kClusterYards + 3.0f }, { 3.0f, kClusterYards },
                         { kClusterYards, kClusterYards }, { kClusterYards, kClusterYards + 3.0f }, { kClusterYards + 3.0f, kClusterYards } };
            }

            void AfterStage(Player& p) override
            {
                EnterStance(p, kBattleStance);
                SetRage(p, 0);
            }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                steps.push_back(Wait(600));
                for (uint32 charge = 0; charge < 3; ++charge)
                {
                    Step step = Wait(kStepMs);
                    step.target = charge * 3;
                    steps.push_back(step);
                }
                return steps;
            }

            std::vector<SpellPrint> Prints() const override { return BlitzPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !p || !camel || st.targets.size() < 9)
                {
                    return;
                }
                Mark(st, k, atRead);
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (k == 0)
                {
                    return;
                }
                if (atRead)
                {
                    uint32 stunned = 0;
                    for (uint32 i = (k - 1) * 3; i < (k - 1) * 3 + 3; ++i)
                    {
                        Creature* const member = Get(st.targets[i]);
                        stunned += member && member->HasAura(kChargeStun) ? 1 : 0;
                    }
                    reads["stunned"] = stunned;
                    return;
                }
                if (k == 1)
                {
                    p->RemoveAurasDueToSpell(kBlitzRank2);
                }
                else if (k == 2)
                {
                    PutAura(p, kBlitzRank1, p);
                }
                else
                {
                    p->RemoveAurasDueToSpell(kBlitzRank1);
                    PutAura(p, kBlitzRank2, p);
                }
                m_rec.Note("Blitz: rank 1 " + HolderOf(p, kBlitzRank1) + ", rank 2 " + HolderOf(p, kBlitzRank2));
                p->CombatStop();
                for (size_t i = 0; i < st.targets.size(); ++i)
                {
                    if (Creature* const member = Get(st.targets[i]))
                    {
                        member->CombatStop();
                    }
                }
                p->RemoveSpellCooldown(kCharge, true);
                SetRage(*p, 0);
                PlanExploration(st, camel->Where().X(), camel->Where().Y(), camel->Where().Z());
                reads["cast"] = CastAsHandler(p, kCharge, camel, uint8(k + 1)) ? 1 : 0;
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(kSteps) + ")";
                }
                std::string rage;
                std::string stunned;
                bool ok = true;
                static std::string const wantRage[] = { "150", "200", "250" };
                for (uint32 charge = 0; charge < 3; ++charge)
                {
                    std::string const amount = EnergizeAmounts(charge + 1, kChargeRageBonus);
                    rage += std::string(charge ? "/" : "") + (amount.empty() ? "none" : amount);
                    stunned += std::string(charge ? "/" : "") + std::to_string(Kept(st, charge + 1, "stunned"));
                    ok = ok && Kept(st, charge + 1, "cast") == 1 && amount == wantRage[charge] &&
                         Kept(st, charge + 1, "stunned") == int64(charge + 1);
                }
                std::string const value = "rage=" + rage + ",stunned=" + stunned;
                std::string const detail =
                    "Charge gives 15, 20 and 25 rage (109128 cast with the second effect's value, 150 raised by Blitz's 50 and 100) "
                    "and stuns the target and one and two more with no Blitz, rank 1 and rank 2";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kCharge = 100;
            static constexpr uint32 kChargeStun = 7922;
            static constexpr uint32 kChargeRageBonus = 109128;
            static constexpr uint32 kBlitzRank1 = 80976;
            static constexpr uint32 kBlitzRank2 = 80977;
            static constexpr float kClusterYards = 20.0f;
            static constexpr uint32 kCamelLevel = 81;
            static constexpr uint32 kStepMs = 2500;
            static constexpr uint32 kSteps = 4;
        };
    }

    void RegisterWarriorBlitzScenarios(Runner& r)
    {
        r.Register(new WarriorBlitz());
    }
}
