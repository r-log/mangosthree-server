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
#include <utility>
#include <vector>

/**
 * @file ScenariosWarriorDeepWounds.cpp
 * @brief The scenarios of Deep Wounds: the tick and the damage bonuses it takes (1871), the roll of the unspent damage
 * (1872), the sources of a bleed (1873) and the bleed of a critical hit an absorb took whole (1885).
 */

namespace Harness
{
    using namespace WarriorScenarios;

    namespace
    {
        /// The fingerprints of what the Arms staging puts on him and of what the scenarios cast or read: Mortal Strike
        /// (12294), Anger Management (12296), Two-Handed Weapon Specialization (12712), Strikes of Opportunity (76838),
        /// War Academy rank 3 (84572), Blitz rank 2 (80977), Deep Wounds' three ranks (12834, 12849, 12867) and what they
        /// trigger (12162, 12850, 12868), the bleed (12721), Enrage (57519), Overpower (7384), Heroic Strike (78), Heroic
        /// Throw (57755), Execute (5308), Rend (772) and its bleed (94009), as prints.py writes them from the client data;
        /// the base prints (the stances, Defensive State, Victorious State and Victorious) come from WarriorPrints.
        std::vector<SpellPrint> const& DeepWoundsPrints()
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
// 80977: 49 fields, fnv 9d454427
{ 80977, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 17 }, { "eff0.EffectSpellClassMask.Flags", 16777216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", 100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 12 }, { "eff1.EffectSpellClassMask.Flags", 1 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 12834: 26 fields, fnv 512292a5
{ 12834, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 12162 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 12162: 26 fields, fnv 486cb2c3
{ 12162, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 12849: 26 fields, fnv c0d12ec3
{ 12849, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 12850 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 12850: 26 fields, fnv 486cb2c3
{ 12850, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 12867: 26 fields, fnv c3b1a970
{ 12867, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 12868 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 12868: 26 fields, fnv 486cb2c3
{ 12868, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 12721: 26 fields, fnv bff18737
{ 12721, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 1000 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 15 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 57519: 26 fields, fnv 3ba14c2b
{ 57519, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 7384: 49 fields, fnv 3d0de64e
{ 7384, { { "eff0.present", 1 }, { "eff0.Effect", 31 }, { "eff0.EffectBasePoints", 77 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRealPointsPerLevel", 1062467535 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 78: 49 fields, fnv 9ebf1251
{ 78, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 3 }, { "eff1.EffectBasePoints", 60 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRealPointsPerLevel", 1056964608 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 57755: 26 fields, fnv 0f6d1699
{ 57755, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 12 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 5308: 49 fields, fnv 83719c47
{ 5308, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 57 }, { "eff0.EffectChainAmplitude", 1050253722 }, { "eff0.EffectRealPointsPerLevel", 1059850289 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 772: 26 fields, fnv c2ae2765
{ 772, { { "eff0.present", 1 }, { "eff0.Effect", 64 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 94009 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 94009: 26 fields, fnv f803906b
{ 94009, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 15 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /// What the three scenarios share: the Arms staging with Deep Wounds rank 3 (War Academy rank 3 and Blitz rank 2
        /// are the five points the tier above them asks for), a two-hander in his main hand, Battle Stance, and a Camel
        /// three yards ahead.
        class DeepWoundsScenario : public WarriorStrikeScenario
        {
        public:
            DeepWoundsScenario(char const* name, int order, char const* category) : WarriorStrikeScenario(name, order, category) {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return ArmsTalents({ kWarAcademyRank3, kBlitzRank2, kDeepWoundsRank3 });
            }

            std::vector<SpellPrint> Prints() const override { return DeepWoundsPrints(); }

            void AfterStage(Player& p) override
            {
                m_weapon = GiveTwoHander(p) != NULL;
                EnterStance(p, kBattleStance);
                SetRage(p, 0);
                m_rec.Note(std::string("his two-hander: ") + (m_weapon ? "equipped" : "not equipped"));
            }

            /// Rage to the most, a hit, no block and a crit armed for the next special attack of his; `tickCrit` arms one
            /// more crit, for the first roll after the hit's (a tick of the bleed would ask it: it cannot crit).
            static void ForceCrit(Player& p, bool tickCrit)
            {
                SetRage(p, 1000);
                DropForced();
                Force(p, Combat::ForcedRoll::SpecialHit, Combat::ForcedOutcome::Hit);
                Force(p, Combat::ForcedRoll::SpecialBlock, Combat::ForcedOutcome::Hit);
                Force(p, Combat::ForcedRoll::SpecialCrit, Combat::ForcedOutcome::Crit);
                if (tickCrit)
                {
                    Force(p, Combat::ForcedRoll::SpecialCrit, Combat::ForcedOutcome::Crit);
                }
            }

            /// The crit rolls of his that the forced source answered to this point.
            static uint32 CritAsksAnswered()
            {
                uint32 answered = 0;
                std::vector<ForcedOutcomes::Asked> const asks = ForcedOutcomes::LogFrom(0);
                for (size_t i = 0; i < asks.size(); ++i)
                {
                    if (asks[i].roll == Combat::ForcedRoll::SpecialCrit && asks[i].answered)
                    {
                        ++answered;
                    }
                }
                return answered;
            }

            /// His main hand's average damage as the field holds it, in hundredths: the average Deep Wounds takes its
            /// share of (the off hand is not held).
            static int64 FieldAverageHundredths(Player const& p)
            {
                double const average = (double(p.GetFloatValue(UNIT_FIELD_MINDAMAGE)) + double(p.GetFloatValue(UNIT_FIELD_MAXDAMAGE))) / 2.0;
                return int64(std::llround(average * 100.0));
            }

            /// The tick the 15595 text of rank 3 gives for an average of `hundredths`: 48% of it over the six ticks of the
            /// bleed's 6000 ms at its 1000 ms period, the fraction cut off as the engine cuts it.
            static int64 TickOf(int64 hundredths)
            {
                float const average = float(double(hundredths) / 100.0);
                return int64(int32(average * 48 / 100) / 6);
            }

            /// Whether every tick of `ticks` is within 1% (or 2 points) of `want` and none crit.
            static bool AllNear(std::vector<PeriodicTickRead> const& ticks, int64 want)
            {
                for (size_t i = 0; i < ticks.size(); ++i)
                {
                    if (ticks[i].crit || !NearTo(double(ticks[i].amount), double(want), 1.0, 2.0))
                    {
                        return false;
                    }
                }
                return !ticks.empty();
            }

            static constexpr uint32 kMortalStrike = 12294;
            static constexpr uint32 kBleed = 12721;                 ///< aura 3, period 1000, 6000 ms, cannot crit
            static constexpr uint32 kEnrage = 57519;                ///< aura 79, +10% physical damage done
            static constexpr uint32 kWarAcademyRank3 = 84572;       ///< the Arms tab's first talent (10134), rank 3
            static constexpr uint32 kBlitzRank2 = 80977;            ///< Blitz (9664), rank 2: with War Academy the five points of tier 0
            static constexpr uint32 kDeepWoundsRank3 = 12867;       ///< Deep Wounds (8176), rank 3: 48% of the weapon's average over 6 s

            bool m_weapon = false;
        };

        /**
         * S1871 `warrior-deep-wounds`: a level 85 human warrior in Battle Stance with a two-hander, Deep Wounds rank 3
         * (12867) and a Camel three yards ahead. A Mortal Strike (12294) forced to crit puts the bleed (12721) on the Camel:
         * its six ticks, one every 1000 ms, are read from the combat log and each is judged against the 15595 text, which
         * reads 48% of the weapon's average damage over 6 sec: the tick is `int(0.48 x the field's average / 6)`, the
         * average read from his damage fields (UNIT_FIELD_MINDAMAGE and MAXDAMAGE, which already hold his percent damage
         * auras). A second crit is armed for the first roll after the hit's: the bleed's tick would ask it, and the bleed
         * cannot crit (Ex2 0x20000004), so the tick never reaches the roll and the answer stays unspent (DW-6: the
         * crit-rolls count reads 1 after the first bleed, 2 after the second, one each of the two hits). Then Enrage
         * (57519, +10% physical damage done) is put on him by call and a second Mortal Strike crit makes a second bleed,
         * judged against the average that holds Enrage. The field average is printed (it holds his attack power x the
         * weapon's own speed / 14; the normalized-speed alternative of part A question 2 swaps that speed for 3.3 s, and the
         * note below prints its terms: the attack power and the main hand's speed).
         *
         * `deepWounds`: `tick=<first tick>/<wanted>,ticks=<n>,enrage=<first tick>/<wanted>,ticks=<n>,crits=<crit ticks>,
         * rolls=<crit rolls answered after the first bleed>/<after the second>,field=<average>/<average with Enrage>`. OK
         * when all six ticks of each bleed are within 1% (or 2) of the wanted one and none crit, and rolls read 1/2. The
         * bleed takes the warrior's damage bonuses once on both trees: the field holds them, and the client marks 12721 with
         * no damage mods (Ex6 0x20000000), so its done step returns before the percent auras (Battle Stance's 5%, Enrage's
         * 10%) could count again. OK on the master and on the head (part A DW-2 works).
         */
        class WarriorDeepWounds : public DeepWoundsScenario
        {
        public:
            WarriorDeepWounds() : DeepWoundsScenario("warrior-deep-wounds", 1871, "deepWounds") {}

        protected:
            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                steps.push_back(Wait(600));                 // k0: its read arms the first crit
                Step first = Cast(kMortalStrike, true);     // k1: the first bleed starts at its hit
                first.clearCooldown = true;
                steps.push_back(first);
                steps.push_back(Wait(2500));                // k2
                steps.push_back(Wait(1500));                // k3: the bleed is over 6 s after k1; its read arms the second
                Step second = Cast(kMortalStrike, true);    // k4, 6.5 s after k1: the second bleed
                second.clearCooldown = true;
                steps.push_back(second);
                steps.push_back(Wait(2500));                // k5
                steps.push_back(Wait(2500));                // k6
                return steps;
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
                    if (k == kFirst || k == kSecond)
                    {
                        reads["avg"] = FieldAverageHundredths(*p);
                        BleedRead const bleed = BleedView(*camel, p->GetObjectGuid(), kBleed);
                        reads["held"] = bleed.found ? 1 : 0;
                        m_rec.Note("the field average " + U(uint32(reads["avg"])) + " hundredths, attack power " + U(uint32(AttackPowerOf(*p))) +
                                   ", main hand speed " + U(p->GetAttackTime(BASE_ATTACK)) + " ms; the bleed on the Camel: " +
                                   (bleed.found ? "held" : "not held") + ", " + U(bleed.remainingTicks) + " ticks of " + U(bleed.periodMs) + " ms");
                    }
                    return;
                }
                if (k == 0)
                {
                    ForceCrit(*p, true);
                }
                else if (k == kBetween)
                {
                    reads["rolls"] = int64(CritAsksAnswered());
                    PutAura(p, kEnrage, p);
                    m_rec.Note("Enrage put on him by call: " + HolderOf(p, kEnrage) + "; the crit rolls answered to this point: " + U(CritAsksAnswered()));
                    ForceCrit(*p, true);
                }
                else if (k == kSteps - 1)
                {
                    reads["rolls"] = int64(CritAsksAnswered());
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
                std::vector<PeriodicTickRead> first;
                std::vector<PeriodicTickRead> second;
                for (uint32 k = kFirst; k < kSecond; ++k)
                {
                    std::vector<PeriodicTickRead> const ticks = PeriodicTicksOf(k, kBleed);
                    first.insert(first.end(), ticks.begin(), ticks.end());
                }
                for (uint32 k = kSecond; k < kSteps; ++k)
                {
                    std::vector<PeriodicTickRead> const ticks = PeriodicTicksOf(k, kBleed);
                    second.insert(second.end(), ticks.begin(), ticks.end());
                }
                int64 const averageFirst = Kept(st, kFirst, "avg");
                int64 const averageSecond = Kept(st, kSecond, "avg");
                int64 const wantFirst = TickOf(averageFirst);
                int64 const wantSecond = TickOf(averageSecond);
                uint32 crits = 0;
                for (size_t i = 0; i < first.size(); ++i)
                {
                    crits += first[i].crit ? 1 : 0;
                }
                for (size_t i = 0; i < second.size(); ++i)
                {
                    crits += second[i].crit ? 1 : 0;
                }
                int64 const tickFirst = first.empty() ? 0 : first[0].amount;
                int64 const tickSecond = second.empty() ? 0 : second[0].amount;
                int64 const rollsFirst = Kept(st, kBetween, "rolls");
                int64 const rollsSecond = Kept(st, kSteps - 1, "rolls");
                std::string const value = "tick=" + std::to_string(tickFirst) + "/" + std::to_string(wantFirst) + ",ticks=" + U(uint32(first.size())) +
                                          ",enrage=" + std::to_string(tickSecond) + "/" + std::to_string(wantSecond) + ",ticks=" + U(uint32(second.size())) +
                                          ",crits=" + U(crits) + ",rolls=" + std::to_string(rollsFirst) + "/" + std::to_string(rollsSecond) +
                                          ",field=" + std::to_string(averageFirst) + "/" + std::to_string(averageSecond);
                bool const ok = first.size() == 6 && second.size() == 6 && AllNear(first, wantFirst) && AllNear(second, wantSecond) &&
                                crits == 0 && rollsFirst == 1 && rollsSecond == 2 && Kept(st, kFirst, "held") == 1 &&
                                Kept(st, kSecond, "held") == 1 && averageSecond > averageFirst;
                std::string const detail =
                    "Deep Wounds rank 3 (12867) bleeds (12721) six ticks of 48% of his weapon's average damage over six, the average "
                    "his damage fields hold with his damage auras, once: the bleed takes the warrior's damage bonuses once, with "
                    "Enrage on him too, and no tick crits though one crit roll was armed for it (the roll stays unspent)";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kFirst = 1;
            static constexpr uint32 kBetween = 3;
            static constexpr uint32 kSecond = 4;
            static constexpr size_t kSteps = 7;
        };

        /**
         * S1872 `warrior-deep-wounds-roll`: the same staging; two Mortal Strike crits 2.5 s apart with the same weapon and
         * attack power. The second hit lands with the first bleed on the Camel at its third second (two ticks of 1000 ms
         * dealt, four left, the next due in 500 ms). The bleed's recast by the same caster rolls what the old one had not
         * dealt into the new one, as the retail sniff's 72 refreshes read: the new tick is (the new tick x 6 + the old tick x
         * the ticks left) / 7, 7 ticks, and the holder's duration 6500 ms (6000 and the 500 ms the old one had before its
         * next tick). The holder is read right after the second cast; the first tick of the new bleed is read from the log
         * (3.0 s after the first cast).
         *
         * `deepWoundsRoll`: `first=<first bleed's tick>,left=<ticks>/7,ms=<holder time left>,holder=<its tick>/<wanted>,
         * logged=<first logged tick of the second bleed>/<wanted>`, the wanted tick the first one's times 10 over 7. OK at
         * 7 ticks, between 6400 and 6500 ms, and both amounts within 1% (or 2) of the wanted one. The master's recast
         * replaces the bleed with the new tick alone (BUG: the unspent damage is lost); the head's rolls it (OK). The
         * ticks and the duration read the same on both trees.
         *
         * A last step guards the other way (no munching: two hits in one server update both count): in one act two white
         * swings of his, both forced to crit, land on the Camel (the bleed taken off it first), the second one's bleed
         * rolls the first one's six unspent ticks into its own six, so the holder read right after them is
         * `same=<its tick>/<wanted>/<ticks>`, the wanted tick `12 x first / 7` over 7 ticks. OK on both trees: the master
         * already rolls a second hit of the same update, and the line keeps it so.
         */
        class WarriorDeepWoundsRoll : public DeepWoundsScenario
        {
        public:
            WarriorDeepWoundsRoll() : DeepWoundsScenario("warrior-deep-wounds-roll", 1872, "deepWoundsRoll") {}

        protected:
            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                steps.push_back(Wait(600));                 // k0: its read arms the first crit
                Step first = Cast(kMortalStrike, true);     // k1
                first.clearCooldown = true;
                steps.push_back(first);
                Step second = Cast(kMortalStrike, true);    // k2, 2.5 s after k1
                second.clearCooldown = true;
                steps.push_back(second);
                steps.push_back(Wait(2500));                // k3
                steps.push_back(Wait(2500));                // k4: the 7 ticks of the second bleed end 6.5 s after k2's hit
                steps.push_back(Wait(2500));                // k5
                steps.push_back(Wait(600));                 // k6: two crits of his white swings in its act
                return steps;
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
                    if (k == kSame)
                    {
                        // the bleed of the second part taken off, both held in combat, then two white swings, each a forced
                        // crit, in this one act; the holder is read right after them
                        camel->Auras().RemoveAurasByCasterSpell(kBleed, p->GetObjectGuid());
                        HoldInCombat(*p, *camel);
                        DropForced();
                        Force(*p, Combat::ForcedRoll::WhiteSwing, Combat::ForcedOutcome::Crit);
                        Force(*p, Combat::ForcedRoll::WhiteSwing, Combat::ForcedOutcome::Crit);
                        StrikeAt(*p, camel);
                        StrikeAt(*p, camel);
                        DropForced();
                        BleedRead const bleed = BleedView(*camel, p->GetObjectGuid(), kBleed);
                        reads["sameHeld"] = bleed.found ? 1 : 0;
                        reads["sameTicks"] = int64(bleed.remainingTicks);
                        reads["sameAmount"] = int64(bleed.amount);
                        m_rec.Note(std::string("two white crits in one act: the bleed ") + (bleed.found ? "held" : "not held") + ", " +
                                   U(bleed.remainingTicks) + " ticks left, a tick of " + std::to_string(bleed.amount));
                        return;
                    }
                    if (k == kFirst || k == kSecond)
                    {
                        BleedRead const bleed = BleedView(*camel, p->GetObjectGuid(), kBleed);
                        reads["held"] = bleed.found ? 1 : 0;
                        reads["ticks"] = int64(bleed.remainingTicks);
                        reads["ms"] = int64(bleed.remainingMs);
                        reads["amount"] = int64(bleed.amount);
                        reads["before"] = int64(bleed.amountBeforeDone);
                        m_rec.Note(std::string("the bleed on the Camel after cast ") + U(k) + ": " + (bleed.found ? "held" : "not held") + ", " +
                                   U(bleed.remainingTicks) + " ticks of " + U(bleed.periodMs) + " ms left, " + std::to_string(bleed.remainingMs) +
                                   " ms, a tick of " + std::to_string(bleed.amount) + " (" + std::to_string(bleed.amountBeforeDone) + " before his bonus)");
                    }
                    return;
                }
                if (k + 1 < kSteps && IsCast(st.steps[k + 1]))
                {
                    ForceCrit(*p, false);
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
                std::vector<PeriodicTickRead> const before = PeriodicTicksOf(kFirst, kBleed);
                std::vector<PeriodicTickRead> const after = PeriodicTicksOf(kSecond, kBleed);
                int64 const firstTick = before.empty() ? 0 : before[0].amount;
                double const wanted = double(firstTick) * 10.0 / 7.0;
                int64 const left = Kept(st, kSecond, "ticks");
                int64 const ms = Kept(st, kSecond, "ms");
                int64 const holder = Kept(st, kSecond, "amount");
                int64 const logged = after.empty() ? 0 : after[0].amount;
                // two crits in one update: the second's bleed rolls the first's six ticks into its own six
                double const wantedSame = double(firstTick) * 12.0 / 7.0;
                int64 const same = Kept(st, kSame, "sameAmount");
                int64 const sameTicks = Kept(st, kSame, "sameTicks");
                std::string const value = "first=" + std::to_string(firstTick) + ",left=" + std::to_string(left) + "/7,ms=" + std::to_string(ms) +
                                          ",holder=" + std::to_string(holder) + "/" + std::to_string(std::lround(wanted)) +
                                          ",logged=" + std::to_string(logged) + "/" + std::to_string(std::lround(wanted)) +
                                          ",same=" + std::to_string(same) + "/" + std::to_string(std::lround(wantedSame)) + "/" +
                                          std::to_string(sameTicks);
                bool const ok = firstTick > 0 && Kept(st, kFirst, "held") == 1 && Kept(st, kSecond, "held") == 1 && left == 7 &&
                                ms >= 6400 && ms <= 6500 && NearTo(double(holder), wanted, 1.0, 2.0) &&
                                !after.empty() && NearTo(double(logged), wanted, 1.0, 2.0) && Kept(st, kSame, "sameHeld") == 1 &&
                                sameTicks == 7 && NearTo(double(same), wantedSame, 1.0, 2.0);
                std::string const detail =
                    "a second critical strike of the same warrior's while Deep Wounds runs puts a bleed of seven ticks and 6500 ms that "
                    "holds the unspent damage of the first, (6 ticks of the new amount and the 4 left of the old one) over 7, as the "
                    "retail sniff's refreshes read";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kFirst = 1;
            static constexpr uint32 kSecond = 2;
            static constexpr uint32 kSame = 6;
            static constexpr size_t kSteps = 7;
        };

        /**
         * S1873 `warrior-deep-wounds-sources`: the same staging with the spells of the sources taught. A critical hit of each
         * of these starts the bleed on the Camel (the bleed is taken off it after each read): a white swing (forced to crit),
         * Mortal Strike (12294), Overpower (7384, after a dodged swing), Heroic Strike (78), Heroic Throw (57755) and Execute
         * (5308, the Camel at 15% of its health), each cast with a plain hit and a crit forced. A forced crit of a Rend (772)
         * tick starts none: the bleed's proc flags (69972) carry no periodic bit (the proof of the controller's ruling 3), and
         * the crit is evidenced by the crit flag of Rend's tick in the combat log. Bladestorm's ticks are 1891's.
         *
         * `deepWoundsSources`: `swing=<y/n>,mortalStrike=<y/n>,overpower=<y/n>,heroicStrike=<y/n>,heroicThrow=<y/n>,
         * execute=<y/n>,rendTick=<y/n>(crit ticks <n>)`. OK at `y` for the six hits and `n` for the tick of Rend, which crit
         * at least once, on both trees.
         */
        class WarriorDeepWoundsSources : public DeepWoundsScenario
        {
        public:
            WarriorDeepWoundsSources() : DeepWoundsScenario("warrior-deep-wounds-sources", 1873, "deepWoundsSources") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kOverpower, kHeroicStrike, kHeroicThrow, kExecute, kRend }; }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                steps.push_back(Wait(600));                 // k0
                steps.push_back(Wait(1500));                // k1: the white swing, in its act
                steps.push_back(CritCast(kMortalStrike));   // k2
                steps.push_back(Wait(1200));                // k3: the dodged swing Overpower is usable after, in its act
                steps.push_back(CritCast(kOverpower));      // k4
                steps.push_back(CritCast(kHeroicStrike));   // k5
                steps.push_back(CritCast(kHeroicThrow));    // k6
                steps.push_back(CritCast(kExecute));        // k7
                Step rend = Cast(kRend, false);             // k8: its ticks are armed to crit
                rend.aura = true;
                rend.clearCooldown = true;
                steps.push_back(rend);
                return steps;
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
                    if (k == 1)
                    {
                        // his white swing forced to crit: the proc runs inside the swing
                        HoldInCombat(*p, *camel);
                        DropForced();
                        Force(*p, Combat::ForcedRoll::WhiteSwing, Combat::ForcedOutcome::Crit);
                        StrikeAt(*p, camel);
                    }
                    else if (k == 3)
                    {
                        // a dodged swing: the Camel becomes his combo target, the mark Overpower asks for
                        DropForced();
                        Force(*p, Combat::ForcedRoll::WhiteSwing, Combat::ForcedOutcome::Dodge);
                        StrikeAt(*p, camel);
                    }
                    return;
                }
                if (k >= 1 && k <= kSteps - 2)
                {
                    // the bleed this step started, if any, read and taken off
                    BleedRead const bleed = BleedView(*camel, p->GetObjectGuid(), kBleed);
                    reads["bleed"] = bleed.found ? 1 : 0;
                    m_rec.Note(std::string("after step ") + U(k) + ": the bleed on the Camel " + (bleed.found ? "held" : "not held") + ", " +
                               U(bleed.remainingTicks) + " ticks left");
                    camel->Auras().RemoveAurasDueToSpell(kBleed);
                }
                if (k == kSteps - 2)
                {
                    // Rend: a hit, and every roll after it a crit (the cast asks none of its own: the first is its first tick's)
                    HoldInCombat(*p, *camel);
                    camel->SetHealth(camel->GetMaxHealth());
                    SetRage(*p, 1000);
                    DropForced();
                    Force(*p, Combat::ForcedRoll::SpecialHit, Combat::ForcedOutcome::Hit);
                    for (uint32 roll = 0; roll < 6; ++roll)
                    {
                        Force(*p, Combat::ForcedRoll::SpecialCrit, Combat::ForcedOutcome::Crit);
                    }
                }
                else if (k == kSteps - 1)
                {
                    BleedRead const bleed = BleedView(*camel, p->GetObjectGuid(), kBleed);
                    reads["bleed"] = bleed.found ? 1 : 0;
                    std::vector<PeriodicTickRead> const ticks = PeriodicTicksOf(k, kRendBleed);
                    uint32 crits = 0;
                    for (size_t i = 0; i < ticks.size(); ++i)
                    {
                        crits += ticks[i].crit ? 1 : 0;
                    }
                    reads["crits"] = int64(crits);
                    m_rec.Note(std::string("after Rend: the bleed on the Camel ") + (bleed.found ? "held" : "not held") + "; Rend's ticks logged " +
                               U(uint32(ticks.size())) + ", " + U(crits) + " of them crits");
                }
                else if (k + 1 < kSteps && (IsCast(st.steps[k + 1]) || k == 0))
                {
                    // the next hit: all the rage, a plain hit and a crit forced; the Camel wounded for Execute
                    HoldInCombat(*p, *camel);
                    ForceCrit(*p, false);
                    camel->SetHealth(k + 1 == kExecuteStep ? camel->GetMaxHealth() * 15 / 100 : camel->GetMaxHealth());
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
                struct Source { char const* word; uint32 step; };
                static Source const sources[] = { { "swing", 1 }, { "mortalStrike", 2 }, { "overpower", 4 }, { "heroicStrike", 5 },
                                                  { "heroicThrow", 6 }, { "execute", 7 } };
                std::string value = "";
                bool all = true;
                for (size_t i = 0; i < 6; ++i)
                {
                    bool const started = Kept(st, sources[i].step, "bleed") == 1;
                    all = all && started;
                    value += std::string(i ? "," : "") + sources[i].word + "=" + (started ? "y" : "n");
                }
                bool const tickStarts = Kept(st, kSteps - 1, "bleed") == 1;
                int64 const crits = Kept(st, kSteps - 1, "crits");
                value += std::string(",rendTick=") + (tickStarts ? "y" : "n") + "(crit ticks " + std::to_string(crits) + ")";
                bool const ok = all && !tickStarts && crits >= 1;
                std::string const detail =
                    "a critical hit of a white swing, Mortal Strike, Overpower, Heroic Strike, Heroic Throw and Execute starts the "
                    "bleed (proc flags 69972), and a critical tick of Rend, which the log shows crit, starts none";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kOverpower = 7384;
            static constexpr uint32 kHeroicStrike = 78;
            static constexpr uint32 kHeroicThrow = 57755;
            static constexpr uint32 kExecute = 5308;
            static constexpr uint32 kRend = 772;
            static constexpr uint32 kRendBleed = 94009;             ///< aura 3, period 3000
            static constexpr uint32 kExecuteStep = 7;
            static constexpr size_t kSteps = 9;

            /// A cast of `spell` with its cooldown taken off first, which must crit (the forced crit's).
            static Step CritCast(uint32 spell)
            {
                Step cast = Cast(spell, true);
                cast.clearCooldown = true;
                return cast;
            }

            /// He and the Camel held in combat with each other (out of combat a decay tick could take rage before a cast).
            static void HoldInCombat(Player& p, Creature& camel)
            {
                camel.Combat().AddThreat(&p, 100.0f);
                p.Combat().SetInCombatWith(&camel);
                camel.Combat().SetInCombatWith(&p);
            }
        };

        /**
         * S1885 `warrior-deep-wounds-absorbed`: a critical hit that an absorb takes whole still starts the bleed. The same
         * staging; a Power Word: Shield (17) is put on the Camel by call with its absorb set to a million, then a Mortal
         * Strike (12294) is forced to crit.
         *
         * `deepWoundsAbsorbed`: `absorbed=<absorb the strike spent>,lost=<health the Camel lost>,held=<y/n>,tick=<the
         * bleed's tick>/<wanted>`, the wanted tick `int(0.48 x the field's average / 6)` of 1871: the bleed is computed
         * from the weapon's average damage, not from the damage dealt. OK when the absorb spent some, the Camel lost no
         * health, the bleed is held and its tick is within 1% (or 2) of the wanted one.
         */
        class WarriorDeepWoundsAbsorbed : public DeepWoundsScenario
        {
        public:
            WarriorDeepWoundsAbsorbed() : DeepWoundsScenario("warrior-deep-wounds-absorbed", 1885, "deepWoundsAbsorbed") {}

        protected:
            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = DeepWoundsPrints();
                std::vector<SpellPrint> const shield =
                {
// 17: 26 fields, fnv bff13de9
{ 17, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 69 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                };
                prints.insert(prints.end(), shield.begin(), shield.end());
                return prints;
            }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                steps.push_back(Wait(600));                 // k0: its read puts the shield on the Camel and arms the crit
                Step strike = Cast(kMortalStrike, true);    // k1
                strike.clearCooldown = true;
                steps.push_back(strike);
                return steps;
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !p || !camel)
                {
                    return;
                }
                Mark(st, k, atRead);
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (k == 0 && atRead)
                {
                    PutAura(camel, kShield, camel);
                    Aura* const absorb = AbsorbOf(*camel);
                    if (absorb)
                    {
                        absorb->GetModifier()->m_amount = kAbsorb;
                    }
                    reads["health"] = int64(camel->GetHealth());
                    m_shieldHeld = absorb != NULL;
                    m_rec.Note(std::string("the Camel's Power Word: Shield put on by call: ") + (absorb ? "held" : "not held"));
                    ForceCrit(*p, false);
                }
                else if (k == kStrike && !atRead)
                {
                    Aura* const absorb = AbsorbOf(*camel);
                    BleedRead const bleed = BleedView(*camel, p->GetObjectGuid(), kBleed);
                    reads["absorbed"] = absorb ? int64(kAbsorb - absorb->GetModifier()->m_amount) : -1;
                    reads["health"] = int64(camel->GetHealth());
                    reads["held"] = bleed.found ? 1 : 0;
                    reads["amount"] = int64(bleed.amount);
                    reads["avg"] = FieldAverageHundredths(*p);
                    m_rec.Note("the absorb spent " + std::to_string(reads["absorbed"]) + "; the bleed on the Camel: " +
                               (bleed.found ? "held" : "not held") + ", a tick of " + std::to_string(bleed.amount));
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!m_weapon || !m_shieldHeld)
                {
                    return "INVALID(his two-hander or the Camel's shield did not hold)";
                }
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                int64 const absorbed = Kept(st, kStrike, "absorbed");
                int64 const lost = Kept(st, 0, "health") - Kept(st, kStrike, "health");
                int64 const held = Kept(st, kStrike, "held");
                int64 const tick = Kept(st, kStrike, "amount");
                int64 const wanted = TickOf(Kept(st, kStrike, "avg"));
                std::string const value = "absorbed=" + std::to_string(absorbed) + ",lost=" + std::to_string(lost) +
                                          ",held=" + (held == 1 ? "y" : "n") + ",tick=" + std::to_string(held == 1 ? tick : 0) +
                                          "/" + std::to_string(wanted);
                bool const ok = absorbed > 0 && lost == 0 && held == 1 && wanted > 0 &&
                                NearTo(double(tick), double(wanted), 1.0, 2.0);
                std::string const detail =
                    "a Mortal Strike that crits and is absorbed whole starts Deep Wounds, its tick from the weapon's average "
                    "damage as for a hit that gets through";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static Aura* AbsorbOf(Unit& unit)
            {
                SpellAuraHolder* const shield = unit.Auras().GetSpellAuraHolder(kShield);
                return shield ? shield->GetAuraByEffectIndex(EFFECT_INDEX_0) : NULL;
            }

            static constexpr uint32 kShield = 17;                   ///< Power Word: Shield: aura 69, absorb all schools
            static constexpr int32 kAbsorb = 1000000;
            static constexpr uint32 kStrike = 1;
            static constexpr size_t kSteps = 2;

            bool m_shieldHeld = false;
        };
    }

    void RegisterWarriorDeepWoundsScenarios(Runner& r)
    {
        r.Register(new WarriorDeepWounds());
        r.Register(new WarriorDeepWoundsRoll());
        r.Register(new WarriorDeepWoundsSources());
        r.Register(new WarriorDeepWoundsAbsorbed());
    }
}
