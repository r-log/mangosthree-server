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

#include "Harness/scenarios/paladin/PaladinScenarioHelpers.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosPaladinHandOfLight.cpp
 * @brief The scenario of the Retribution mastery Hand of Light (2067): its exact percent of the whole hit of Crusader
 * Strike, Templar's Verdict and Divine Storm, Inquisition's part in it, an absorbed parent, and a hit that is never
 * dodged or parried.
 */

namespace Harness
{
    using namespace PaladinScenarios;

    namespace
    {
        /// The fingerprints of what scenario 2067 casts, learns or puts on him beyond the base prints: Templar's
        /// Verdict (85256), Crusader Strike (35395), Divine Storm (53385), the mastery Hand of Light (76672) and its
        /// hit (96172), the Mastery passive (86474), Inquisition (84963), Avenging Wrath (31884), the primary spells
        /// the Retribution tree teaches (Sheath of Light 53503, Two-Handed Weapon Specialization 20113, Judgements of
        /// the Bold 89901 and its mana 89906), the ranks of RetPath (Crusade 31868 and its trigger 94686, Improved
        /// Judgement 87175, Guardian's Favor 20175, Rule of Law 87461) and the creature absorb of AbsorbOnCamel (Shield
        /// of Bones 91629), as prints.py writes them from the client data.
        std::vector<SpellPrint> const& HandOfLightPrints()
        {
            static std::vector<SpellPrint> const prints = PaladinPrints(
            {
// 85256: 26 fields, fnv a7931d17
{ 85256, { { "eff0.present", 1 }, { "eff0.Effect", 31 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 35395: 72 fields, fnv 0a1bc219
{ 35395, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 135 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 30 }, { "eff2.EffectBasePoints", 1 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 9 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 53385: 72 fields, fnv cd0267ed
{ 53385, { { "eff0.present", 1 }, { "eff0.Effect", 30 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 9 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 3 }, { "eff1.EffectBasePoints", 25 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 31 }, { "eff2.EffectBasePoints", 100 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectRadiusIndex_0", 14 }, { "eff2.ImplicitTarget_0", 22 }, { "eff2.ImplicitTarget_1", 15 }, { "eff2.EffectIndex", 2 } } },
// 76672: 49 fields, fnv 553e62a0
{ 76672, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBonusCoefficient", 1074161254 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2 }, { "eff0.EffectSpellClassMask.Flags", 33554432 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 210 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 96172: 26 fields, fnv 35fff313
{ 96172, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectAmplitude", 1065353216 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 86474: 26 fields, fnv d7de8265
{ 86474, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 318 }, { "eff0.EffectBasePoints", 8 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 84963: 26 fields, fnv 7eb9b96a
{ 84963, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 31884: 72 fields, fnv 24166043
{ 31884, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 136 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 127 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 108 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 11 }, { "eff2.EffectSpellClassMask.Flags", 549755813888 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 53503: 72 fields, fnv eb4c5ec7
{ 53503, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 237 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 126 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 238 }, { "eff1.EffectBasePoints", 30 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 127 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 55 }, { "eff2.EffectBasePoints", 8 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 20113: 26 fields, fnv 4beee85b
{ 20113, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 25 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 89901: 26 fields, fnv 54f2d9cc
{ 89901, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 25 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 89906: 26 fields, fnv 72e26b0b
{ 89906, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 24 }, { "eff0.EffectAuraPeriod", 1000 }, { "eff0.EffectBasePoints", 25 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 31868: 72 fields, fnv dc3f4837
{ 31868, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 1548112374005760 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", 30 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 1548112374005760 }, { "eff1.EffectSpellClassMask.Flags2", 532480 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 231 }, { "eff2.EffectBasePoints", 300 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectTriggerSpell", 94686 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 94686: 26 fields, fnv 14bec0ba
{ 94686, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 2147483648 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 87175: 26 fields, fnv d89d18bb
{ 87175, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 5 }, { "eff0.EffectSpellClassMask.Flags", 8388608 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 20175: 49 fields, fnv 84097c7e
{ 20175, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", -120000 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 11 }, { "eff0.EffectSpellClassMask.Flags", 128 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", 4000 }, { "eff1.EffectBonusCoefficient", 1065353216 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 1 }, { "eff1.EffectSpellClassMask.Flags", 16 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 87461: 26 fields, fnv fe60eb15
{ 87461, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7 }, { "eff0.EffectSpellClassMask.Flags", 1266637395197952 }, { "eff0.EffectSpellClassMask.Flags2", 540672 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 91629: 26 fields, fnv a88e95e3
{ 91629, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 69 }, { "eff0.EffectBasePoints", 100000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /// `hundredths` (a number of hundredths) as a decimal with two places: 1680 is `16.80`.
        std::string TwoPlaces(int64 hundredths)
        {
            char text[48];
            std::snprintf(text, sizeof(text), "%lld.%02lld", static_cast<long long>(hundredths / 100),
                          static_cast<long long>(std::llabs(hundredths % 100)));
            return text;
        }

        /// What one parent hit and its Hand of Light hits came to: the sums of the logs' damage and absorbed part of
        /// the parent spell and of 96172, and how many logs of each.
        struct Pair
        {
            int64 parent = 0;           ///< the parent's damage and absorbed part, summed over its logs
            int64 hand = 0;             ///< Hand of Light's, summed over its logs
            uint32 parents = 0;         ///< the parent's logs
            uint32 hands = 0;           ///< Hand of Light's logs
            bool crit = false;          ///< a log of either was a crit
        };

        /**
         * S2067 `paladin-hand-of-light`: a level 85 human paladin who has learned the Retribution path (RetPath:
         * Crusade, Improved Judgement, Guardian's Favor, Rule of Law, five points a tier) and Divine Storm, so that the
         * tree names Retribution his primary one and teaches Templar's Verdict and the mastery Hand of Light (76672);
         * taught Crusader Strike (35395) and the Mastery passive (86474: his mastery is 0 without it, 8 points with it,
         * 16.8 percent at 2.1 a point), a two-hander (3.6 s) in his hands, his main hand's damage held to one value,
         * and two Camels, the second three yards to the first one's side (both inside Divine Storm's 8 yards), each
         * with its armor taken off in the act. Ten steps 2.5 s apart, each acting at its start, his attacks made
         * certain by the fixture (a hit, no block, no crit) and each cast made as the cast handler makes it; each
         * judged from the damage logs of the parent and of 96172 in the step's window, a hit's whole being its damage
         * and its absorbed part:
         *  - step 0: Crusader Strike at the first Camel with his mastery at 8 points: Hand of Light's hit against the
         *    exact percent (2.1 times his mastery points) of the parent;
         *  - step 1: 1000 mastery rating added by call (13.58 points, 28.51 percent) for one Crusader Strike, then
         *    taken off: the same, with a percent that has a fraction;
         *  - step 2: Templar's Verdict at 3 Holy Power; step 3: Divine Storm at both Camels: one Hand of Light for each
         *    Camel it damaged, each of its own parent;
         *  - step 4: Inquisition (84963, +30 percent Holy damage) put on him by call, Crusader Strike: Hand of Light's
         *    share of its parent against step 0's; step 5: Avenging Wrath (31884, +20 percent damage of every school,
         *    which is no Holy-only percent) in its place: the same share, the parent's own 20 percent counted in the
         *    parent;
         *  - step 6: the first Camel holding AbsorbOnCamel's absorb, Templar's Verdict at 3 Holy Power: the parent
         *    deals nothing and an absorb takes all of it, and Hand of Light is the exact percent of that whole;
         *  - steps 7 and 8: Crusader Strike with a dodge (7) and a parry (8) armed after the parent's own hit, for the
         *    roll Hand of Light's hit would ask: asked or not by the cast;
         *  - step 9: nothing (the last read).
         *
         * `handOfLight`: `pct=<step 0>/<step 1>,cs=<token>,tv=<token>,ds=<n>x<token>,inq=x<ratio>,aw=x<ratio>,
         * absorbed=<token>,avoid=<dodge>/<parry>`. A percent is the expected one (16.80, 28.51: 2.1 times his mastery
         * points, in hundredths) when Hand of Light's hit is within a point of that percent of the parent, else the
         * percent it was; a token is `exact` for the same, else the percent it was; a ratio is Hand of Light's share of
         * the step's parent over step 0's (the Holy-only damage percents of 84963 give 1.30, Avenging Wrath none,
         * 1.00); `avoid` is `unasked` when the armed outcome was not taken by the cast's rolls, else `dodge` or
         * `parry`. OK at `pct=16.80/28.51,cs=exact,tv=exact,ds=2xexact,inq=x1.30,aw=x1.00,absorbed=exact,
         * avoid=unasked/unasked`; at the W3 master (Hand of Light's percent is the aura's whole number, 16 and 28, its
         * hit is the percent of the damage dealt alone, truncated, 1 for an absorbed parent, Inquisition does not reach
         * it and the roll is made) it reads
         * `pct=<15.97-16.00>/<27.97-28.00>,cs=<15.97-16.00>,tv=<15.97-16.00>,ds=2x<15.97-16.00>,inq=x1.00,aw=x1.00,
         * absorbed=<100 over the parent, about 0.03-0.04>,avoid=dodge/parry` (BUG): the truncation takes under a point,
         * so a percent lies within 100 over the parent below 16 or 28 (parents of 3,000 or more), never above.
         * INVALID when the spellbook refuses a cast, a parent hit is not as many plain logs as it should be, or an
         * armed outcome was taken by the parent.
         */
        class PaladinHandOfLight : public PaladinSealScenario
        {
        public:
            PaladinHandOfLight() : PaladinSealScenario("paladin-hand-of-light", 2067, "handOfLight") {}

        protected:
            /// Crusader Strike and the Mastery passive: his stage teaches them. Templar's Verdict comes with the tree,
            /// Divine Storm with its talent.
            std::vector<uint32> KitSpells() const override { return Appended({ kCrusaderStrike }, RetMasteryKit()); }

            /// The path's ranks, then Divine Storm (tier 2: ten points in the tree before it).
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return PaladinTalents(Appended(RetPath(), { kDivineStorm }));
            }

            /// The second Camel: three yards to the first one's side, four yards from him.
            std::vector<std::pair<float, float> > ExtraTargets() const override
            {
                return { { 0.0f, kSecondCamelSide } };
            }

            /// Divine Storm heals the most injured of his party (54172, him alone here) for a share of its damage: the
            /// persistence plan allows its healing criteria. A tree whose Divine Storm heals nothing fires none.
            bool Heals() const override { return true; }

            void AfterStage(Player& p) override
            {
                m_hands = GiveTwoHander(p) != NULL;
                m_rec.Note(std::string("his two-hander: ") + (m_hands ? "equipped" : "not equipped"));
            }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    steps.push_back(Wait(kStepMs));
                }
                return steps;
            }

            std::vector<SpellPrint> Prints() const override { return HandOfLightPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead || !p || !camel || k == kLastStep)
                {
                    return;
                }
                Creature* second = st.targets.size() > 1 ? Get(st.targets[1]) : NULL;
                std::map<std::string, int64>& reads = st.seen[k].reads;
                switch (k)
                {
                    case kPlainStep:
                        Act(*p, camel, second, kCrusaderStrike, 0, k, reads);
                        break;
                    case kRatedStep:
                        p->ApplyRatingMod(CR_MASTERY, kMasteryRating, true);
                        Act(*p, camel, second, kCrusaderStrike, 0, k, reads);
                        p->ApplyRatingMod(CR_MASTERY, kMasteryRating, false);
                        break;
                    case kVerdictStep:
                        Act(*p, camel, second, kTemplarsVerdict, kMaxHolyPower, k, reads);
                        break;
                    case kStormStep:
                        Act(*p, camel, second, kDivineStorm, 0, k, reads);
                        break;
                    case kInquisitionStep:
                        PutAura(p, kInquisition, p);
                        Act(*p, camel, second, kCrusaderStrike, 0, k, reads);
                        p->Auras().RemoveAurasDueToSpell(kInquisition);
                        break;
                    case kWrathStep:
                        PutAura(p, kAvengingWrath, p);
                        Act(*p, camel, second, kCrusaderStrike, 0, k, reads);
                        p->Auras().RemoveAurasDueToSpell(kAvengingWrath);
                        break;
                    case kAbsorbStep:
                        reads["absorbOn"] = AbsorbOnCamel(*camel) ? 1 : 0;
                        Act(*p, camel, second, kTemplarsVerdict, kMaxHolyPower, k, reads);
                        AbsorbOffCamel(*camel);
                        break;
                    case kDodgeStep:
                        Act(*p, camel, second, kCrusaderStrike, 0, k, reads, Combat::ForcedOutcome::Dodge);
                        break;
                    case kParryStep:
                        Act(*p, camel, second, kCrusaderStrike, 0, k, reads, Combat::ForcedOutcome::Parry);
                        break;
                    default:
                        break;
                }
                m_rec.Note("step " + U(k + 1) + ": mastery " + TwoPlaces(reads["mastery"]) + " points, " +
                           TwoPlaces(reads["pct"]) + " percent, the cast " +
                           (reads["cast"] ? "was taken" : "was refused by the spellbook"));
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " +
                           U(uint32(kSteps)) + ")";
                }
                if (!m_hands || st.targets.size() < 2)
                {
                    return "INVALID(his two-hander did not hold or the second Camel was not spawned; the notes name "
                           "what he holds)";
                }
                for (uint32 k = 0; k < kLastStep; ++k)
                {
                    if (Kept(st, k, "cast") == 0)
                    {
                        return "INVALID(the spellbook refused a cast at step " + U(k + 1) + ")";
                    }
                }
                if (Kept(st, kAbsorbStep, "absorbOn") != 1)
                {
                    return "INVALID(the Camel did not take the absorb of " + U(kAbsorbOnCamelSpell) + ")";
                }
                if (Kept(st, kDodgeStep, "armedTaken") == 1 || Kept(st, kParryStep, "armedTaken") == 1)
                {
                    // the armed outcome was handed to a roll before Hand of Light's: the parent itself avoided
                    return "INVALID(the parent's own roll took the armed outcome)";
                }

                Pair plain = Read(kPlainStep, kCrusaderStrike);
                Pair rated = Read(kRatedStep, kCrusaderStrike);
                Pair verdict = Read(kVerdictStep, kTemplarsVerdict);
                Pair storm = Read(kStormStep, kDivineStorm);
                Pair inquisition = Read(kInquisitionStep, kCrusaderStrike);
                Pair wrath = Read(kWrathStep, kCrusaderStrike);
                Pair absorbed = Read(kAbsorbStep, kTemplarsVerdict);
                if (plain.parents != 1 || rated.parents != 1 || verdict.parents != 1 || storm.parents != 2 ||
                    inquisition.parents != 1 || wrath.parents != 1 || absorbed.parents != 1)
                {
                    return "INVALID(a parent hit is not the logs it should be: " + U(plain.parents) + "/" +
                           U(rated.parents) + "/" + U(verdict.parents) + "/" + U(storm.parents) + "/" +
                           U(inquisition.parents) + "/" + U(wrath.parents) + "/" + U(absorbed.parents) +
                           " logs of the parent in steps 1 to 4, 5, 6 and 7)";
                }

                bool exact = true;
                // the percents of the two ratings, then each parent against the percent of its own step
                std::string const percentPlain = Percent(plain, Kept(st, kPlainStep, "pct"), exact);
                std::string const percentRated = Percent(rated, Kept(st, kRatedStep, "pct"), exact);
                std::string const cs = Token(plain, Kept(st, kPlainStep, "pct"), exact);
                std::string const tv = Token(verdict, Kept(st, kVerdictStep, "pct"), exact);
                std::string const absorbedToken = Token(absorbed, Kept(st, kAbsorbStep, "pct"), exact);

                // Divine Storm: one Hand of Light for each Camel the hit damaged, each against its own parent
                std::vector<HitLog> const stormParents = HitLogs(kStormStep, kDivineStorm);
                std::vector<HitLog> const stormHands = HitLogs(kStormStep, kHandOfLightHit);
                bool stormFits = true;
                std::string stormBad;
                for (size_t i = 0; i < stormHands.size() && i < stormParents.size(); ++i)
                {
                    Pair one;
                    one.parent = int64(stormParents[i].damage) + int64(stormParents[i].absorb);
                    one.hand = int64(stormHands[i].damage) + int64(stormHands[i].absorb);
                    one.parents = 1;
                    one.hands = 1;
                    bool fits = true;
                    std::string const token = Token(one, Kept(st, kStormStep, "pct"), fits);
                    if (!fits && stormBad.empty())
                    {
                        stormBad = token;           // the first Camel's hit that did not fit
                    }
                    stormFits = stormFits && fits;
                }
                std::string const stormToken = U(uint32(stormHands.size())) + "x" +
                                               (stormBad.empty() ? std::string("exact") : stormBad);
                exact = exact && stormFits && stormHands.size() == 2 && stormParents.size() == 2;

                // Inquisition and Avenging Wrath: Hand of Light's share of the parent over step 0's
                std::string const inquisitionRatio = Ratio(inquisition, plain);
                std::string const wrathRatio = Ratio(wrath, plain);

                std::string const dodge = Kept(st, kDodgeStep, "taken") == 1 ? "dodge" : "unasked";
                std::string const parry = Kept(st, kParryStep, "taken") == 1 ? "parry" : "unasked";

                std::string const value = "pct=" + percentPlain + "/" + percentRated + ",cs=" + cs + ",tv=" + tv +
                                          ",ds=" + stormToken + ",inq=x" + inquisitionRatio + ",aw=x" + wrathRatio +
                                          ",absorbed=" + absorbedToken + ",avoid=" + dodge + "/" + parry;
                bool const ok = exact && inquisitionRatio == "1.30" && wrathRatio == "1.00" && dodge == "unasked" &&
                                parry == "unasked";
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "Hand of Light deals the exact mastery percent (2.1 a point: " + percentPlain + " and " +
                       percentRated + " percent) of the whole hit of Crusader Strike, Templar's Verdict and Divine "
                       "Storm, its absorbed part included, one for each Camel Divine Storm damaged; 30 percent more "
                       "under Inquisition (a Holy-only percent), none for Avenging Wrath's; it is never dodged or "
                       "parried; his mastery " + TwoPlaces(Kept(st, kPlainStep, "mastery")) + " and " +
                       TwoPlaces(Kept(st, kRatedStep, "mastery")) + " points, the parents " +
                       std::to_string(plain.parent) + ", " + std::to_string(rated.parent) + ", " +
                       std::to_string(verdict.parent) + ", " + std::to_string(absorbed.parent) +
                       " (the last whole absorbed))";
            }

        private:
            /// One act: both Camels' armor and health, his weapon hit held, his combat held with the Camel, `spell`
            /// made ready, his Holy Power set to `holyPower` (a spell that is no spender is cast with 0), the rolls of
            /// the parent made certain, then the cast at the first Camel as the cast handler makes it. `avoided`, a
            /// dodge or a parry, is armed after the parent's rolls, for the next special-hit roll of his: Hand of
            /// Light's hit at a base that rolls it. What the act kept: his mastery points (`mastery`) and the percent
            /// they give (`pct`), both in hundredths, the cast (`cast`), whether the armed outcome was taken by a roll
            /// (`taken`) and whether the parent's own roll took it (`armedTaken`: the first ask of the log answered
            /// with it).
            void Act(Player& p, Creature* camel, Creature* second, uint32 spell, uint32 holyPower, uint32 k,
                     std::map<std::string, int64>& reads,
                     Combat::ForcedOutcome avoided = Combat::ForcedOutcome::Hit)
            {
                for (Creature* each : { camel, second })
                {
                    if (each)
                    {
                        each->SetHealth(each->GetMaxHealth());
                        NoArmor(*each);
                    }
                }
                HoldInCombat(p, *camel);
                if (second)
                {
                    HoldInCombat(p, *second);
                }
                reads["held"] = int64(HoldWeaponDamage(p));
                ReadyCast(p, spell);
                if (holyPower)
                {
                    reads["before"] = int64(SetHolyPower(p, holyPower));
                }
                reads["mastery"] = MasteryPoints(p);
                reads["pct"] = int64(std::lround(kMasteryCoefficient * p.GetFloatValue(PLAYER_MASTERY) * 100.0f));
                size_t const asked = ForcedOutcomes::LogSize();
                if (avoided == Combat::ForcedOutcome::Hit)
                {
                    ArmSealRolls(p);
                }
                else
                {
                    ForceCleanHit(p);
                    Force(p, Combat::ForcedRoll::SpecialHit, avoided);
                }
                reads["cast"] = int64(CastAsHandler(&p, spell, camel, uint8(k + 1)));
                if (avoided != Combat::ForcedOutcome::Hit)
                {
                    reads["taken"] = Took(p, asked, avoided, 1) ? 1 : 0;
                    reads["armedTaken"] = Took(p, asked, avoided, 0) ? 1 : 0;
                }
                DropForced();
                p.Combat().AttackStop();
            }

            /// Whether a special-hit ask of his since the log held `from` asks, the `index`th of them (0: the first),
            /// was answered with `outcome`.
            static bool Took(Player const& p, size_t from, Combat::ForcedOutcome outcome, size_t index)
            {
                uint64 const mine = p.GetObjectGuid().GetRawValue();
                size_t seen = 0;
                for (ForcedOutcomes::Asked const& ask : ForcedOutcomes::LogFrom(from))
                {
                    if (ask.attacker != mine || ask.roll != Combat::ForcedRoll::SpecialHit)
                    {
                        continue;
                    }
                    if (seen++ == index)
                    {
                        return ask.answered && ask.outcome == outcome;
                    }
                }
                return false;
            }

            /// The logs of step k's `parent` hit and of Hand of Light's hit, summed.
            Pair Read(uint32 k, uint32 parent) const
            {
                Pair pair;
                for (HitLog const& log : HitLogs(k, parent))
                {
                    pair.parent += int64(log.damage) + int64(log.absorb);
                    pair.parents += 1;
                    pair.crit = pair.crit || log.crit;
                }
                for (HitLog const& log : HitLogs(k, kHandOfLightHit))
                {
                    pair.hand += int64(log.damage) + int64(log.absorb);
                    pair.hands += 1;
                    pair.crit = pair.crit || log.crit;
                }
                return pair;
            }

            /// Whether Hand of Light's part of `pair` is within a point of `pct` hundredths of a percent of the parent.
            static bool Fits(Pair const& pair, int64 pct)
            {
                int64 const want = int64(std::llround(double(pct) * double(pair.parent) / 10000.0));
                return pair.hands >= 1 && std::llabs(pair.hand - want) <= kSlack;
            }

            /// The percent Hand of Light's part of `pair` is of the parent, in hundredths of a percent, rounded.
            static int64 Measured(Pair const& pair)
            {
                return pair.parent > 0 ? int64(std::llround(double(pair.hand) * 10000.0 / double(pair.parent))) : 0;
            }

            /// `pct` as `16.80` when `pair` fits it, else the percent it was; `exact` ends false when it did not fit.
            static std::string Percent(Pair const& pair, int64 pct, bool& exact)
            {
                bool const fits = Fits(pair, pct);
                exact = exact && fits;
                return TwoPlaces(fits ? pct : Measured(pair));
            }

            /// `exact` when `pair` fits `pct`, else the percent it was.
            static std::string Token(Pair const& pair, int64 pct, bool& exact)
            {
                bool const fits = Fits(pair, pct);
                exact = exact && fits;
                return fits ? std::string("exact") : TwoPlaces(Measured(pair));
            }

            /// Hand of Light's share of `pair`'s parent over `reference`'s, two places: `1.30`.
            static std::string Ratio(Pair const& pair, Pair const& reference)
            {
                if (reference.parent <= 0 || reference.hand <= 0 || pair.parent <= 0)
                {
                    return "-";
                }
                double const share = double(pair.hand) / double(pair.parent);
                double const base = double(reference.hand) / double(reference.parent);
                char text[32];
                std::snprintf(text, sizeof(text), "%.2f", share / base);
                return text;
            }

            static constexpr uint32 kCrusaderStrike = 35395;
            static constexpr uint32 kTemplarsVerdict = 85256;
            static constexpr uint32 kDivineStorm = 53385;
            static constexpr uint32 kHandOfLightHit = 96172;
            static constexpr uint32 kInquisition = 84963;
            static constexpr uint32 kAvengingWrath = 31884;
            /// The coefficient of the mastery effect (76672 effect 0): 2.1 percent a point of mastery.
            static constexpr float kMasteryCoefficient = 2.1f;
            /// The mastery rating added for step 1: 13.58 points at level 85 (179.28 rating a point), 28.51 percent.
            static constexpr int32 kMasteryRating = 1000;
            /// The points a hit may be off the exact percent of its parent.
            static constexpr int64 kSlack = 1;
            static constexpr float kSecondCamelSide = 3.0f;
            static constexpr size_t kSteps = 10;
            static constexpr uint32 kStepMs = 2500;
            static constexpr uint32 kPlainStep = 0;
            static constexpr uint32 kRatedStep = 1;
            static constexpr uint32 kVerdictStep = 2;
            static constexpr uint32 kStormStep = 3;
            static constexpr uint32 kInquisitionStep = 4;
            static constexpr uint32 kWrathStep = 5;
            static constexpr uint32 kAbsorbStep = 6;
            static constexpr uint32 kDodgeStep = 7;
            static constexpr uint32 kParryStep = 8;
            static constexpr uint32 kLastStep = 9;

            bool m_hands = false;
        };
    }

    void RegisterPaladinHandOfLightScenarios(Runner& r)
    {
        r.Register(new PaladinHandOfLight());
    }
}
