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

#include <cmath>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosWarriorMeatCleaver.cpp
 * @brief The scenario of Meat Cleaver's stacks (1941): one a cast of Cleave and one a pass of Whirlwind's hands, never
 * one a target, none from other abilities, and the damage they add.
 */

namespace Harness
{
    using namespace WarriorScenarios;

    namespace
    {
        /**
         * S1941 `warrior-meat-cleaver`: a level 85 human warrior in Berserker Stance staged as a Fury warrior
         * (FuryPath(): it holds Meat Cleaver rank 2, 12950, whose buff 85739 adds 10 percent a stack to Cleave and
         * Whirlwind, 3 stacks, 10 s) with Cleave (845), Whirlwind (1680) and Heroic Strike (78) in his kit, three
         * Camels (the first three yards ahead, the others three yards to its sides: NearCamels), him and the first
         * Camel held in combat, his rage at the most, the cooldown and the global cooldown of each cast taken off by
         * call, a plain hit armed for each roll the cast asks (no crit: Flurry's proc is not asked) and every answer of
         * Bloodsurge's chance armed "no". Rank 1 (12329) and its buff (85738) are printed beside rank 2's as the plan's
         * fingerprints; the stage holds neither. Each cast is made in the act of a wait by the cast handler, and the
         * stacks of 85739 on him are read at the act, the cast's procs having run inside it:
         *  1. a two-handed mace (70224), Cleave: it hits two Camels (its chain of 2);
         *  2. the same hands, Whirlwind: it hits all three (a main-hand hit each, no off-hand hit with no weapon
         *     there);
         *  3. a one-hander in each hand (70229, 63799), Whirlwind: three hits of each hand;
         *  4. the buff taken off, Heroic Strike: no stack (it hits one Camel);
         *  5. Bloodthirst: no stack;
         *  6. the buff taken off, Whirlwind again with a weapon in each hand: three hits of each hand;
         *  7. Cleave (it hits two Camels, which the file judges by its hits: a refused cast reads INVALID): the buff
         *     is at 3 stacks; the done step of 10000 (UnitCombat::MeleeDamageBonusDone, as WarriorFuryScenario reads
         *     it) for Whirlwind, Cleave and Bloodthirst with the three stacks, over the same read with the buff taken
         *     off.
         *
         * The client's text reads "Dealing damage with Cleave or Whirlwind increases the damage of Cleave and Whirlwind
         * by 10% for 10 sec. This effect stacks up to 3 times": the buff's first effect adds 10 percent a stack on the
         * class mask of Cleave and Whirlwind. A cast hits every target it reaches and each hit procs the holder: the
         * master gives a stack to each. The head counts a cast once (a Cleave one, a Whirlwind's main-hand hit one and
         * its off-hand hit, 44949, one more: the ruling that it is two passes, each hand's). The world's row of
         * 22.16.042 names Cleave and Whirlwind alone, so Heroic Strike and Bloodthirst give none on either tree.
         *
         * `meatCleaver`: `cleave=<stacks>/<hits>,whirlwind=<stacks>/<hits>,dual=<stacks>/<main-hand hits>/<off-hand
         * hits>,strike=<stacks>,thirst=<stacks>,pair=<stacks>/<off-hand hits>,
         * done=<stacks>/<Whirlwind's ratio>/<Cleave's>/<Bloodthirst's>`, the ratios in thousandths of the same read
         * with no buff. OK at
         * `cleave=1/2,whirlwind=2/3,dual=3/3/3,strike=0,thirst=0,pair=2/3,done=3/1300/1300/1000`. The master reads
         * `cleave=2/2,whirlwind=3/3,pair=3/3` (BUG: a stack a target).
         */
        class WarriorMeatCleaver : public WarriorSlamScenario
        {
        public:
            WarriorMeatCleaver() : WarriorSlamScenario("warrior-meat-cleaver", 1941, "meatCleaver") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kCleave, kWhirlwind, kHeroicStrike }; }

            /// The first Camel and two more, three yards to its sides: Cleave reaches two, Whirlwind all three.
            std::vector<std::pair<float, float> > ExtraTargets() const override { return NearCamels(2); }

            void AfterStage(Player& p) override
            {
                m_twoHander = GiveTwoHander(p) != NULL;
                EnterStance(p, kBerserkerStance);
                SetRage(p, 0);
            }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps(kSteps);
                steps[kStage] = Wait(kShortMs);
                for (uint32 k = kCleaveStep; k < kSteps; ++k)
                {
                    steps[k] = Wait(kStepMs);
                }
                return steps;
            }

            std::vector<SpellPrint> Prints() const override
            {
                return BloodthirstPrints({
// 845: 49 fields, fnv ed261d3c
{ 845, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectChainTargets", 2 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 1680: 72 fields, fnv a49cb74a
{ 1680, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 14 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 15 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 46 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRadiusIndex_1", 14 }, { "eff1.EffectRealPointsPerLevel", 1054682907 }, { "eff1.ImplicitTarget_0", 22 }, { "eff1.ImplicitTarget_1", 15 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 64 }, { "eff2.EffectBasePoints", 6 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectTriggerSpell", 44949 }, { "eff2.ImplicitTarget_0", 22 }, { "eff2.EffectIndex", 2 } } },
// 44949: 49 fields, fnv cde1b4d1
{ 44949, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 14 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 15 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 46 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRadiusIndex_1", 14 }, { "eff1.EffectRealPointsPerLevel", 1054682907 }, { "eff1.ImplicitTarget_0", 22 }, { "eff1.ImplicitTarget_1", 15 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 78: 49 fields, fnv 9ebf1251
{ 78, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 3 }, { "eff1.EffectBasePoints", 60 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRealPointsPerLevel", 1056964608 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 12329: 26 fields, fnv d1332bd8
{ 12329, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 85738 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 85738: 26 fields, fnv 2f36dea3
{ 85738, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 17184063488 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !p || !camel)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                switch (k)
                {
                    case kStage:
                        reads["talent"] = Holds(p, kMeatCleaverRank2);
                        reads["known"] = p->HasSpell(kCleave) && p->HasSpell(kWhirlwind) && p->HasSpell(kHeroicStrike) ? 1 : 0;
                        m_rec.Note("Meat Cleaver rank 2 held " + std::to_string(reads["talent"]) + ", his two-hander " +
                                   (m_twoHander ? "equipped" : "not equipped") + ", Cleave, Whirlwind and Heroic Strike known " +
                                   std::to_string(reads["known"]) + ", Camels " + U(uint32(st.targets.size())));
                        break;
                    case kCleaveStep:
                        CastAt(*p, *camel, k, kCleave, reads);
                        break;
                    case kWhirlwindStep:
                        CastAt(*p, *camel, k, kWhirlwind, reads);
                        break;
                    case kDualStep:
                        m_dual = GiveDualWield(*p);
                        CastAt(*p, *camel, k, kWhirlwind, reads);
                        break;
                    case kStrikeStep:
                        p->Auras().RemoveAurasDueToSpell(kBuffRank2);
                        CastAt(*p, *camel, k, kHeroicStrike, reads);
                        break;
                    case kThirstStep:
                        CastAt(*p, *camel, k, kBloodthirst, reads);
                        p->Auras().RemoveAurasDueToSpell(kBloodthirstBuff);
                        break;
                    case kPairStep:
                        p->Auras().RemoveAurasDueToSpell(kBuffRank2);
                        CastAt(*p, *camel, k, kWhirlwind, reads);
                        break;
                    default:
                        CastAt(*p, *camel, k, kCleave, reads);
                        ReadDone(*p, *camel, reads);
                        break;
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                auto read = [&st](uint32 k, char const* name) { return Kept(st, k, name); };
                auto hits = [this](uint32 k, uint32 spell) { return int64(AmountsIn(k, spell).size()); };
                auto number = [](int64 value) { return std::to_string(value); };
                std::string const value =
                    "cleave=" + number(read(kCleaveStep, "stacks")) + "/" + number(hits(kCleaveStep, kCleave)) +
                    ",whirlwind=" + number(read(kWhirlwindStep, "stacks")) + "/" + number(hits(kWhirlwindStep, kWhirlwind)) +
                    ",dual=" + number(read(kDualStep, "stacks")) + "/" + number(hits(kDualStep, kWhirlwind)) + "/" +
                    number(hits(kDualStep, kOffHandHit)) + ",strike=" + number(read(kStrikeStep, "stacks")) + ",thirst=" +
                    number(read(kThirstStep, "stacks")) + ",pair=" + number(read(kPairStep, "stacks")) + "/" +
                    number(hits(kPairStep, kOffHandHit)) + ",done=" + number(read(kDoneStep, "stacks")) + "/" +
                    number(read(kDoneStep, "ratioWhirlwind")) + "/" + number(read(kDoneStep, "ratioCleave")) + "/" +
                    number(read(kDoneStep, "ratioThirst"));
                // the targets each cast reached: two for Cleave, three for Whirlwind's main hand, none off hand with a
                // two-hander, three of each hand with a weapon in each
                bool const staged = m_twoHander && m_dual && read(kStage, "talent") == 1 && read(kStage, "known") == 1 &&
                                    st.targets.size() == 3 && hits(kCleaveStep, kCleave) == 2 &&
                                    hits(kWhirlwindStep, kWhirlwind) == 3 && hits(kWhirlwindStep, kOffHandHit) == 0 &&
                                    hits(kDualStep, kWhirlwind) == 3 && hits(kDualStep, kOffHandHit) == 3 &&
                                    hits(kStrikeStep, kHeroicStrike) == 1 && hits(kThirstStep, kBloodthirst) == 1 &&
                                    hits(kPairStep, kWhirlwind) == 3 && hits(kPairStep, kOffHandHit) == 3 &&
                                    hits(kDoneStep, kCleave) == 2;
                if (!staged)
                {
                    return "INVALID(his two-hander or his dual-wield set did not hold, Meat Cleaver was not his, or a cast did not reach "
                           "the targets the scenario counts; the notes name which: " + value + ")";
                }
                bool const ok = value == "cleave=1/2,whirlwind=2/3,dual=3/3/3,strike=0,thirst=0,pair=2/3,done=3/1300/1300/1000";
                std::string const detail =
                    "Cleave gives Meat Cleaver one stack a cast and Whirlwind one for each hand's pass, whatever the number of enemies "
                    "it hits (the master gives one for each enemy hit), Heroic Strike and Bloodthirst give none, and three stacks of "
                    "10 percent make Cleave's and Whirlwind's done damage 1.30 and Bloodthirst's 1.00";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// The steps, in order.
            enum : uint32
            {
                kStage, kCleaveStep, kWhirlwindStep, kDualStep, kStrikeStep, kThirstStep, kPairStep, kDoneStep,
                kSteps
            };

            /// Cleave (the 6 and 45 percent of attack power, 30 rage), Heroic Strike (78) and Whirlwind's off-hand hit.
            static constexpr uint32 kCleave = 845;
            static constexpr uint32 kOffHandHit = 44949;
            /// Meat Cleaver rank 2 (on the path) and its buff: 10 percent a stack, 3 stacks, 10000 ms.
            static constexpr uint32 kMeatCleaverRank2 = 12950;
            static constexpr uint32 kBuffRank2 = 85739;
            /// The answers of Bloodsurge's chance a cast takes: a hit asks it for each target and each hand, and so
            /// does a cast end; the answers no roll takes are dropped after the cast.
            static constexpr uint32 kManyAnswers = 12;
            /// The plain hits armed for a cast: a set for each target of each hand.
            static constexpr uint32 kHitSets = 6;

            bool m_twoHander = false;           ///< the two-hander held in his main hand at the stage
            bool m_dual = false;                ///< the one-hander in each hand held at the third step

            /// The stack amount of the holder of `spell` on `unit`; 0 for none.
            static int64 StacksOf(Unit* unit, uint32 spell)
            {
                SpellAuraHolder const* holder = unit ? unit->Auras().GetSpellAuraHolder(spell) : NULL;
                return holder ? int64(holder->GetStackAmount()) : 0;
            }

            /// His cast of `spell` at the first Camel in the act of step k: him and the Camel held in combat, his rage
            /// at the most, the spell's cooldown and the global cooldown off, a plain hit armed for each roll and every
            /// answer of Bloodsurge's chance armed "no". Kept in `reads`: `cast` (the spell the cast handler took) and
            /// `stacks` (the buff's stack amount on him right after the cast, which has run its procs).
            void CastAt(Player& p, Creature& camel, uint32 k, uint32 spell, std::map<std::string, int64>& reads)
            {
                DropForced();
                DropForcedProcs();
                camel.SetHealth(camel.GetMaxHealth());
                HoldInCombat(p, camel);
                SetRage(p, kFullRage);
                ReadyAgain(p, spell);
                ForceCleanHits(p, kHitSets);
                for (uint32 answer = 0; answer < kManyAnswers; ++answer)
                {
                    ForceProc(p, kBloodsurgeRank3, false);
                }
                reads["cast"] = int64(CastAsHandler(&p, spell, &camel, uint8(k + 1)));
                p.Combat().AttackStop();
                DropForced();
                DropForcedProcs();
                reads["stacks"] = StacksOf(&p, kBuffRank2);
                m_rec.Note("his " + U(spell) + " at the first Camel: cast " + std::to_string(reads["cast"]) + ", Meat Cleaver's buff holds " +
                           std::to_string(reads["stacks"]) + " stacks");
            }

            /// The done step of 10000 for Whirlwind, Cleave and Bloodthirst with the buff as it stands (the three
            /// stacks), and with it taken off, as thousandths of the second over the first: `ratioWhirlwind`,
            /// `ratioCleave` and `ratioThirst`.
            void ReadDone(Player& p, Creature& camel, std::map<std::string, int64>& reads)
            {
                static uint32 const spells[] = { kWhirlwind, kCleave, kBloodthirst };
                static char const* const names[] = { "ratioWhirlwind", "ratioCleave", "ratioThirst" };
                int64 with[3];
                for (size_t i = 0; i < 3; ++i)
                {
                    with[i] = DoneStepOf(p, &camel, spells[i]);
                }
                p.Auras().RemoveAurasDueToSpell(kBuffRank2);
                for (size_t i = 0; i < 3; ++i)
                {
                    int64 const without = DoneStepOf(p, &camel, spells[i]);
                    reads[names[i]] = without > 0 ? int64(std::lround(double(with[i]) / double(without) * 1000.0)) : -1;
                    m_rec.Note("the done step of " + U(kDoneDamage) + " for " + U(spells[i]) + ": " + std::to_string(with[i]) +
                               " with the buff, " + std::to_string(without) + " without");
                }
            }
        };
    }

    void RegisterWarriorMeatCleaverScenarios(Runner& r)
    {
        r.Register(new WarriorMeatCleaver());
    }
}
