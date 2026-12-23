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
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosPaladinPursuitOfJustice.cpp
 * @brief The scenario of Pursuit of Justice (2073): the charge of Holy Power a stun, a fear or a root gives him, the 8
 * seconds the next gain waits, and the freeze that gives none.
 */

namespace Harness
{
    using namespace PaladinScenarios;

    namespace
    {
        /// The fingerprints of what scenario 2073 casts, learns or puts on him beyond the base prints: the two ranks
        /// of Pursuit of Justice (26022, 26023), the gain (89024) with Blessed Life's (89023) and the aura the gain
        /// starts (32733, a server spell), the Camel's four spells (Charge Stun 7922, Fear 29168, Web 4167, Freezing
        /// Trap 3355), the primary spells the Retribution tree teaches (the mastery Hand of Light 76672 and its hit
        /// 96172, Sheath of Light 53503, Two-Handed Weapon Specialization 20113, Judgements of the Bold 89901 and its
        /// mana 89906) and the first two ranks of RetPath (Crusade 31868 and its trigger 94686, Improved Judgement
        /// 87175: the five points of tier 0 that tier 1 wants), as prints.py writes them from the client data.
        std::vector<SpellPrint> const& PursuitOfJusticePrints()
        {
            static std::vector<SpellPrint> const prints = PaladinPrints(
            {
// 26022: 72 fields, fnv 83487829
{ 26022, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 31 }, { "eff0.EffectBasePoints", 8 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 172 }, { "eff1.EffectBasePoints", 8 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 211 }, { "eff2.EffectBasePoints", 8 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 26023: 72 fields, fnv dc3d1a87
{ 26023, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 31 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 172 }, { "eff1.EffectBasePoints", 15 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 211 }, { "eff2.EffectBasePoints", 15 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 89024: 49 fields, fnv 4975eda6
{ 89024, { { "eff0.present", 1 }, { "eff0.Effect", 30 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 9 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 64 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 32733 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 89023: 49 fields, fnv 4975eda6
{ 89023, { { "eff0.present", 1 }, { "eff0.Effect", 30 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 9 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 64 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 32733 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 32733: the limiter aura is a server spell (spell_template, Rel22_16_047_Paladin_Ret_Proc_Rows), which the client
// data lacks, so prints.py writes no effect for it. Its one effect is an aura (6) of the dummy kind (4) at the target
// kind 1 (the caster), as the row's columns hold it. The entry is on several lines: reach_check.py reads the client
// data's shape and compares only a one-line entry.
{ 32733,
    { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.ImplicitTarget_0", 1 },
      { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 7922: 26 fields, fnv 4fd159da
{ 7922, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 12 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectChainTargets", 1 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 29168: 26 fields, fnv 75a830e7
{ 29168, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 7 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 4167: 26 fields, fnv 87b9776d
{ 4167, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 26 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 7 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 3355: 49 fields, fnv e7e5fe0d
{ 3355, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 12 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 308 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 7 }, { "eff1.EffectSpellClassMask.Flags", -8610300841585804659 }, { "eff1.EffectSpellClassMask.Flags2", 4378441 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 76672: 49 fields, fnv 553e62a0
{ 76672, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBonusCoefficient", 1074161254 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2 }, { "eff0.EffectSpellClassMask.Flags", 33554432 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 210 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 96172: 26 fields, fnv 35fff313
{ 96172, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectAmplitude", 1065353216 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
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
            });
            return prints;
        }

        /// A rate in hundredths as a decimal with two places (`1.15`).
        std::string HundredthsText(int64 hundredths)
        {
            char text[32];
            std::snprintf(text, sizeof(text), "%lld.%02lld", static_cast<long long>(hundredths / 100),
                          static_cast<long long>(hundredths % 100));
            return text;
        }

        /**
         * S2073 `paladin-pursuit-of-justice`: a level 85 human paladin who has learned the first two ranks of the
         * Retribution path (Crusade and Improved Judgement: five points in tier 0) and Pursuit of Justice's second rank
         * (26023, tier 1: its own chance is 100 percent, so no roll is made), and the Camel three yards ahead, which
         * casts at him with its own spells (EnemyCastsAt makes each cast certain to hit; the Camel is hostile for the
         * cast alone) while he is held in combat with it, his Holy Power set to 0 before each, and the control taken
         * off him right after it is read. Four steps 4 s apart, each acting at its start:
         *  - 0: his run speed before any control (the talent's first effect: 15 percent; a fear's own quarter would
         *    lift it), then Charge Stun (7922, a stun of 1.5 s that deals no damage): the Holy Power he holds after
         *    it, whether the limiter 32733 stands, and its maximum duration;
         *  - 1: Fear (29168, 6 s, shadow, no damage), 4 s after the first, with 32733 still on him: the same reads (the
         *    limiter holds the gain off for 8 s, shared with Blessed Life's);
         *  - 2: 32733 taken off him by call, then Web (4167, a root of 5 s, nature, no damage): the same reads;
         *  - 3: 32733 taken off him by call, then Freezing Trap (3355, a stun whose mechanic is a freeze): the same
         *    reads (no gain, and so no limiter).
         *
         * `pursuitOfJustice`: `gains=<stun>/<fear>/<root>/<freeze>,limit=<ms of 32733's duration after the stun, none
         * for no aura>,speed=<his run speed rate at step 0, two places>` (one line), each gain his Holy Power after
         * the control landed. OK at `gains=1/0/1/0,limit=8000,speed=1.15`. At the W3 master nothing casts the gain
         * (the talent's three effects are speeds, whose proc handlers cast nothing), so no control gives any; the
         * speed is the generic aura's and holds there too (BUG): `gains=0/0/0/0,limit=none,speed=1.15`. INVALID when
         * the control of a step did not land on him, when the limiter did not stand at the fear or stood at the root
         * or the freeze before it, or the spellbook of the talent is not his.
         */
        class PaladinPursuitOfJustice : public PaladinSealScenario
        {
        public:
            PaladinPursuitOfJustice() : PaladinSealScenario("paladin-pursuit-of-justice", 2073, "pursuitOfJustice") {}

        protected:
            /// Crusade and Improved Judgement (tier 0: five points), then the talent's second rank (tier 1).
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                std::vector<uint32> const path = RetPath();
                return PaladinTalents({ path[0], path[1], kRankTwo });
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

            std::vector<SpellPrint> Prints() const override { return PursuitOfJusticePrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead || !p || !camel)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (k == kRootStep || k == kFreezeStep)
                {
                    // the 8 seconds end by call: the gain's limiter is the aura, nothing else
                    p->Auras().RemoveAurasDueToSpell(kLimiter);
                }
                reads["rank"] = Holds(p, kRankTwo);
                if (k == kStunStep)
                {
                    // before the first control: a fear's own quarter would lift the rate
                    reads["speed"] = int64(std::lround(double(p->GetSpeedRate(MOVE_RUN)) * 100.0));
                    m_rec.Note("step 1: his run speed rate " + HundredthsText(reads["speed"]) + " before the stun");
                }
                Struck(k, *p, *camel, kControls[k], reads);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " +
                           U(uint32(kSteps)) + ")";
                }
                if (Kept(st, kStunStep, "rank") != 1)
                {
                    return "INVALID(Pursuit of Justice's second rank was not on him)";
                }
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    if (Kept(st, k, "struck") != 1)
                    {
                        return "INVALID(the control of step " + U(k + 1) + " did not land on him)";
                    }
                }
                if (Kept(st, kFearStep, "limiterBefore") != Kept(st, kStunStep, "limiter") ||
                    Kept(st, kRootStep, "limiterBefore") != 0 || Kept(st, kFreezeStep, "limiterBefore") != 0)
                {
                    return "INVALID(the limiter did not stand as the steps need: on him at the fear when the stun "
                           "started it, off him before the root and the freeze)";
                }
                int64 const limitMs = Kept(st, kStunStep, "limitMs");
                int64 const speed = Kept(st, kStunStep, "speed");
                std::string const value =
                    "gains=" + std::to_string(Kept(st, kStunStep, "gain")) + "/" +
                    std::to_string(Kept(st, kFearStep, "gain")) + "/" + std::to_string(Kept(st, kRootStep, "gain")) +
                    "/" + std::to_string(Kept(st, kFreezeStep, "gain")) + ",limit=" +
                    (limitMs > 0 ? std::to_string(limitMs) : std::string("none")) + ",speed=" +
                    HundredthsText(speed);
                bool const ok = Kept(st, kStunStep, "gain") == 1 && Kept(st, kFearStep, "gain") == 0 &&
                                Kept(st, kRootStep, "gain") == 1 && Kept(st, kFreezeStep, "gain") == 0 &&
                                limitMs == kLimitMs && speed == kSpeedHundredths;
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "a stun, a fear or a root that lands on him gives a charge of Holy Power and starts the 8 "
                       "second aura that holds the next gain off (the fear 4 s after the stun gives none; the root "
                       "after the aura is off gives one), a freeze gives none, and the talent's second rank makes him "
                       "run 15 percent faster)";
            }

        private:
            /// One control of the Camel's at him: his Holy Power set to 0, the limiter's state noted, the cast made
            /// (EnemyCastsAt), and what he holds after it kept in the step's reads: `gain` his Holy Power, `limiter`
            /// whether 32733 stands, `limitMs` its maximum duration, `struck` whether the control's holder stands. The
            /// control is taken off him again, so none outlasts its step.
            void Struck(uint32 k, Player& p, Creature& camel, uint32 spell, std::map<std::string, int64>& reads)
            {
                HoldInCombat(p, camel);
                SetHolyPower(p, 0);
                reads["limiterBefore"] = Holds(&p, kLimiter);
                DropForced();
                DropForcedProcs();
                EnemyCastsAt(camel, p, spell);
                reads["struck"] = Holds(&p, spell);
                reads["gain"] = int64(HolyPower(p));
                reads["limiter"] = Holds(&p, kLimiter);
                SpellAuraHolder const* limiter = p.Auras().GetSpellAuraHolder(kLimiter);
                reads["limitMs"] = limiter ? int64(limiter->GetAuraMaxDuration()) : -1;
                p.Auras().RemoveAurasDueToSpell(spell);
                m_rec.Note("step " + U(k + 1) + ": the Camel's " + U(spell) + " " +
                           (reads["struck"] ? "landed" : "did NOT land") + ", his Holy Power after it " +
                           std::to_string(reads["gain"]) + ", the limiter before it " +
                           Word(reads["limiterBefore"] == 1) + " and after it " + Word(reads["limiter"] == 1));
            }

            static constexpr uint32 kRankTwo = 26023;
            /// The aura the gain starts and its own restriction reads: a server spell of 8 s.
            static constexpr uint32 kLimiter = 32733;
            static constexpr int64 kLimitMs = 8000;
            /// His run speed rate with the second rank's first effect (15 percent), in hundredths.
            static constexpr int64 kSpeedHundredths = 115;
            /// The Camel's controls: a stun (mechanic 12) that deals no damage, a fear (5), a root (7) and a stun whose
            /// spell mechanic is a freeze (13), in the steps' order.
            static constexpr uint32 kControls[] = { 7922, 29168, 4167, 3355 };
            static constexpr size_t kSteps = 4;
            static constexpr uint32 kStunStep = 0;
            static constexpr uint32 kFearStep = 1;
            static constexpr uint32 kRootStep = 2;
            static constexpr uint32 kFreezeStep = 3;
            /// 4 s from a step to the next: the fear comes 4 s into the stun's 8.
            static constexpr uint32 kStepMs = 4000;
        };
    }

    void RegisterPaladinPursuitOfJusticeScenarios(Runner& r)
    {
        r.Register(new PaladinPursuitOfJustice());
    }
}
