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

#include "Harness/scenarios/warrior/WarriorScenarioHelpers.h"

#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosWarriorLambsToTheSlaughter.cpp
 * @brief The scenario of Lambs to the Slaughter: Mortal Strike refreshes the warrior's Rend and
 * stacks the Slaughter (1895).
 */

namespace Harness
{
    using namespace WarriorScenarios;

    namespace
    {
        /// The fingerprints of what the Arms staging puts on him (Mortal Strike 12294, Anger Management 12296,
        /// Two-Handed Weapon Specialization 12712, Strikes of Opportunity 76838, War Academy rank 3 84572), of Lambs to
        /// the Slaughter's three ranks (84583, 84587, 84588) and the Slaughter ranks they trigger (84584, 84585, 84586;
        /// only 84586 is staged), of Rend (772) and its bleed (94009) and of Heroic Strike (78), as prints.py writes
        /// them from the client data; the base prints come from WarriorPrints.
        std::vector<SpellPrint> const& LambsPrints()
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
// 84572: 26 fields, fnv a0631a91
{ 84572, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 35459285647360 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 84583: 26 fields, fnv e84d68b9
{ 84583, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 84584 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 84587: 26 fields, fnv 4ab7968e
{ 84587, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 84585 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 84588: 26 fields, fnv c86ae373
{ 84588, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 84586 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 84584: 26 fields, fnv 01c485b5
{ 84584, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 572522500 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 84585: 26 fields, fnv 01c485b5
{ 84585, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 572522500 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 84586: 26 fields, fnv 01c485b5
{ 84586, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 572522500 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 772: 26 fields, fnv c2ae2765
{ 772, { { "eff0.present", 1 }, { "eff0.Effect", 64 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 94009 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 94009: 26 fields, fnv f803906b
{ 94009, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 15 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 78: 49 fields, fnv 9ebf1251
{ 78, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 3 }, { "eff1.EffectBasePoints", 60 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRealPointsPerLevel", 1056964608 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /**
         * S1895 `warrior-lambs-to-the-slaughter`: a level 85 human warrior in Battle Stance with a two-hander, staged
         * by War Academy rank 3 (the first Arms talent, which names the primary tree), Lambs to the Slaughter rank 3
         * (84588: a proc on a hit of Mortal Strike, chance 100, effect 0 a trigger of the Slaughter 84586, +10% on a
         * mask, 15000 ms, three stacks) put on him by call with him its caster (a deep talent is never taught), and two
         * Camels. The steps:
         *  1. Rend (772) on the first Camel (its bleed 94009 lasts 15000 ms, a tick every 3 s from the application);
         *     5 s on, a Mortal Strike (12294) with a plain hit forced: Rend's time left is read before it and in the
         *     cast's own act (the strike is instant, so its hit and the Lambs proc have run by then);
         *  2. two more Mortal Strikes at the first Camel: the Slaughter's stacks read after the first (1) and after the
         *     third (3);
         *  3. the Slaughter taken off him and a Heroic Strike (78): it starts none (the data's proc is Mortal Strike's
         *     alone, DB-WR2 gives the row its mask);
         *  4. Rend taken off the first Camel and a Mortal Strike at the second, which holds none: no Rend appears on
         *     it, and the Slaughter stacks once. A Mortal Strike is armed in the act of the step before it, so no Rend
         *     tick falls between its arming and its roll.
         *
         * `lambs`: `rend=<left before>><left after>(<refreshed y/n>),stacks=<after 1>/<after 3>,heroic=<none/stack>,
         * second=<rend on it y/n>/<stacks>`. OK at `refreshed=y` (the time left in the act in (15000, 18000]: the
         * whole 15000 ms and the due tick, up to 3000 ms; the retail sniff's 15129 to 17930), `stacks=1/3`,
         * `heroic=none` and `second=n/1`. By the 3 s grid from the cast the head reads 15500 (the 500 ms to the tick
         * at 6.0 s) and master 9500. Master: Rend's time left keeps running (BUG: `kept`); the other three read as on
         * the head (the rows are DB-WR2's, applied to both trees).
         */
        class WarriorLambsToTheSlaughter : public WarriorStrikeScenario
        {
        public:
            WarriorLambsToTheSlaughter() : WarriorStrikeScenario("warrior-lambs-to-the-slaughter", 1895, "lambs") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override { return ArmsTalents({ kWarAcademyRank3 }); }

            std::vector<uint32> KitSpells() const override { return { kRend, kMortalStrike, kHeroicStrike }; }

            std::vector<std::pair<float, float> > ExtraTargets() const override { return NearCamels(1); }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                steps.push_back(Wait(600));                     // k0: Lambs put on him; its read arms Rend
                Step rend = Cast(kRend, false);                 // k1: T0
                rend.aura = true;
                rend.clearCooldown = true;
                rend.everyMs = 5000;
                steps.push_back(rend);
                steps.push_back(Wait(500));                     // k2: T0 + 5.0 s, its act arms the first Mortal Strike
                steps.push_back(MortalStrike(0));               // k3: T0 + 5.5 s, read at 7.3 s
                steps.push_back(MortalStrike(0));               // k4: 8.0 s
                steps.push_back(MortalStrike(0));               // k5: 10.5 s
                Step heroic = Cast(kHeroicStrike, false);       // k6: 13.0 s
                heroic.clearCooldown = true;
                steps.push_back(heroic);
                steps.push_back(MortalStrike(1));               // k7: 15.5 s, at the second Camel
                return steps;
            }

            std::vector<SpellPrint> Prints() const override { return LambsPrints(); }

            void AfterStage(Player& p) override
            {
                m_weapon = GiveTwoHander(p) != NULL;
                EnterStance(p, kBattleStance);
                SetRage(p, 0);
                m_rec.Note(std::string("his two-hander: ") + (m_weapon ? "equipped" : "not equipped"));
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !p || !camel)
                {
                    return;
                }
                Mark(st, k, atRead);
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (!atRead)
                {
                    if (k == 0)
                    {
                        PutAura(p, kLambs, p);
                        m_rec.Note("Lambs to the Slaughter's " + U(kLambs) + " put on him by call, he the caster: " + HolderOf(p, kLambs));
                    }
                    else if (k == 2)
                    {
                        reads["rendBefore"] = RendLeft(*p, *camel);
                        Arm(*p);
                    }
                    else if (k == 3)
                    {
                        // the Mortal Strike is instant: its hit and the Lambs proc ran inside the cast call
                        reads["rendAct"] = RendLeft(*p, *camel);
                        m_rec.Note("in the act of Mortal Strike 1: Rend " + std::to_string(reads["rendAct"]) + " ms left");
                    }
                    return;
                }
                if (k == 0)
                {
                    SetRage(*p, 1000);
                    // Rend rolls twice: the cast and its bleed
                    ForceCleanHits(*p, 2);
                }
                else if (k == 3 || k == 4 || k == 5)
                {
                    reads["rend"] = RendLeft(*p, *camel);
                    reads["stacks"] = StacksOf(*p);
                    m_rec.Note("after Mortal Strike " + U(k - 2) + ": Rend " + std::to_string(reads["rend"]) + " ms left, the Slaughter " +
                               std::to_string(reads["stacks"]) + " stack(s)");
                    if (k == 5)
                    {
                        // the Slaughter off him, so that a stack the next strike starts is seen
                        p->Auras().RemoveAurasDueToSpell(kSlaughter);
                    }
                    Arm(*p);
                }
                else if (k == 6)
                {
                    reads["stacks"] = StacksOf(*p);
                    camel->Auras().RemoveAurasByCasterSpell(kRendBleed, p->GetObjectGuid());
                    m_rec.Note("after Heroic Strike: the Slaughter " + std::to_string(reads["stacks"]) + " stack(s); Rend off the first Camel: " +
                               HolderOf(camel, kRendBleed));
                    Arm(*p);
                }
                else if (k == 7)
                {
                    Creature* second = st.targets.size() > 1 ? Get(st.targets[1]) : NULL;
                    reads["secondRend"] = second ? (BleedView(*second, p->GetObjectGuid(), kRendBleed).found ? 1 : 0) : -1;
                    reads["stacks"] = StacksOf(*p);
                    m_rec.Note("after Mortal Strike at the second Camel: Rend on it " + std::to_string(reads["secondRend"]) + ", the Slaughter " +
                               std::to_string(reads["stacks"]) + " stack(s)");
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!m_weapon)
                {
                    return "INVALID(his two-hander did not hold in his main hand; the gear notes name what he holds)";
                }
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                int64 const before = Kept(st, 2, "rendBefore");
                int64 const after = Kept(st, 3, "rendAct");
                bool const refreshed = after > kRendMs && after <= kRendMs + kTickMs;
                int64 const first = Kept(st, 3, "stacks");
                int64 const third = Kept(st, 5, "stacks");
                int64 const heroic = Kept(st, 6, "stacks");
                int64 const secondRend = Kept(st, 7, "secondRend");
                int64 const secondStacks = Kept(st, 7, "stacks");
                std::string const value = "rend=" + std::to_string(before) + ">" + std::to_string(after) + "(" + (refreshed ? "refreshed" : "kept") +
                                          "),stacks=" + std::to_string(first) + "/" + std::to_string(third) + ",heroic=" +
                                          (heroic == 0 ? std::string("none") : std::to_string(heroic)) + ",second=" +
                                          (secondRend == 1 ? "y" : "n") + "/" + std::to_string(secondStacks);
                bool const ok = before > 0 && refreshed && first == 1 && third == 3 && heroic == 0 && secondRend == 0 && secondStacks == 1;
                std::string const detail =
                    "a Mortal Strike (12294) hit at a target that holds the warrior's Rend (94009) refreshes it to its whole duration and "
                    "the due tick, as 69 of 70 hits of the retail 4.3.4 sniff (build 15595, 2012-05-28) do, stacks the Slaughter (84586) "
                    "once a hit up to three, a Heroic Strike (78) starts none, and a target with no Rend gets none";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kRend = 772;
            static constexpr uint32 kRendBleed = 94009;         ///< aura 3, period 3000, 15000 ms
            static constexpr uint32 kMortalStrike = 12294;
            static constexpr uint32 kHeroicStrike = 78;
            static constexpr uint32 kLambs = 84588;             ///< Lambs to the Slaughter rank 3: aura 42 -> 84586
            static constexpr uint32 kSlaughter = 84586;         ///< +10% on a mask, 15000 ms, three stacks
            static constexpr uint32 kWarAcademyRank3 = 84572;   ///< War Academy (10134), rank 3: tier 0
            static constexpr int64 kRendMs = 15000;             ///< Rend's whole duration
            static constexpr int64 kTickMs = 3000;              ///< the longest time to the due tick a refresh adds
            static constexpr size_t kSteps = 8;

            /// A Mortal Strike at Camel `camel` (its index in St::targets), its cooldown taken off first.
            static Step MortalStrike(uint32 camel)
            {
                Step strike = Cast(kMortalStrike, false);
                strike.clearCooldown = true;
                strike.target = camel;
                return strike;
            }

            /// All the rage and a plain hit for the next Mortal Strike.
            static void Arm(Player& p)
            {
                SetRage(p, 1000);
                ForceCleanHit(p);
            }

            /// Rend's time left on `camel`; -1 when the warrior has none on it.
            static int64 RendLeft(Player& p, Creature& camel)
            {
                BleedRead const rend = BleedView(camel, p.GetObjectGuid(), kRendBleed);
                return rend.found ? int64(rend.remainingMs) : -1;
            }

            /// The stacks of the Slaughter he holds; 0 for none.
            static int64 StacksOf(Player& p)
            {
                SpellAuraHolder* const holder = p.Auras().GetSpellAuraHolder(kSlaughter);
                return holder ? int64(holder->GetStackAmount()) : 0;
            }

            bool m_weapon = false;
        };
    }

    void RegisterWarriorLambsToTheSlaughterScenarios(Runner& r)
    {
        r.Register(new WarriorLambsToTheSlaughter());
    }
}
