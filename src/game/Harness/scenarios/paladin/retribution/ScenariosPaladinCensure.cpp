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

#include <cstdlib>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosPaladinCensure.cpp
 * @brief The scenario of Censure, Seal of Truth's damage over time (2017): its stacks, its tick at one stack and at
 * five and its end.
 */

namespace Harness
{
    using namespace PaladinScenarios;

    namespace
    {
        /**
         * S2017 `paladin-censure`: a level 85 human paladin with no talents, a two-hander in his hands and Seal of
         * Truth on him (entered at step 0), and a Camel three yards ahead. Nine steps; each of steps 1 to 5 acts with
         * one white swing forced to a plain hit (the seal's casts of Censure and of its extra hit made certain too),
         * and the steps are spaced so that Censure's ticks (3 s) fall where the stacks are known:
         *  - step 1 (0.5 s after the setup): the first swing; the first tick lands 3 s later (3.5 s), in this step's
         *    windows, at 1 stack;
         *  - steps 2 to 4 (4.0, 6.0 and 8.0 s after the setup): the second to fourth swings; a tick lands in step 3's
         *    windows (6.5 s, 3 stacks) and in step 4's (9.5 s, 4 stacks);
         *  - step 5 (10.0 s): the fifth swing; the next tick (12.5 s) lands in its windows, at 5 stacks, and the
         *    holder's whole duration and the time to its next tick (about 2.5 s) are read in the act;
         *  - step 6 (14.0 s): nothing; step 7 (22.0 s, 12 s after the last swing): the holder's time left, 3 s of its
         *    15 and the tick's 2.5 s; step 8 (29.0 s, 19 s after the last swing): the Camel's holder is gone.
         * The stacks are read at the next step's act, before it swings. Every tick amount is the first tick of its
         * step's windows (the harness's log of Censure's ticks, the amount the Camel took).
         *
         * `censure`: `stacks=<after each swing>,tick=<the tick at 1 stack>/<the tick at 5 stacks>,x5=<yes or no>,
         * duration=<ms, or 15000+rest when it is 15000 and the time to the next tick>,end=<gone or held>`. OK at
         * `stacks=1/2/3/4/5,tick=<A>/<B>,x5=yes,duration=15000+rest,end=gone` (one line), B within the stack count (4)
         * of 5 x A: five stacks tick five times the amount of one, from the same attack power and spell power, each
         * application keeps the tick phase (every tick falls where the first one put it: the ticks of steps 3 to 5 land
         * inside their steps) and the holder ends 15 s and the rest of the running tick after the last swing. A is
         * above 0 (A and B are the attack power's share of the spell: 0.027 of the larger attack power for each stack,
         * the spell power's share 0.014 added, all cut to integers, then the done percents once: at the stage's attack
         * power 1395 and Holy spell power 96 (2026's stage on the record) 37 + 1 = 38 a stack, so A is about 38 and B
         * about 190 with no done percent on him). Before the done step took a periodic damage aura's coefficient terms
         * on an amount of 0 (Censure's base points are 0: UnitCombat::MeleeDamageBonusDone returned it at once), every
         * tick was 0, so the record (the W1a top, world 22.16.045) reads BUG
         * `censure=stacks=1/2/3/4/5,tick=0/0,x5=no,duration=15000,end=gone` (one line; the stacks, the 15000 ms and the
         * end hold, a tick read as 0 is the engine's bug and not a stage that did not hold), and the head reads the OK
         * line above. INVALID only when no tick of Censure is logged in the windows of swing 1 or swing 5.
         */
        class PaladinCensure : public PaladinSealScenario
        {
        public:
            PaladinCensure() : PaladinSealScenario("paladin-censure", 2017, "censure") {}

        protected:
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
                    steps.push_back(Wait(kStepMs[k]));
                }
                return steps;
            }

            std::vector<SpellPrint> Prints() const override { return PaladinPrints(); }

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
                reads["prev"] = int64(StacksOf(*p, *camel, kCensure));
                SpellAuraHolder const* holder = camel->Auras().GetSpellAuraHolder(kCensure, p->GetObjectGuid());
                reads["held"] = holder ? 1 : 0;
                reads["left"] = holder ? int64(holder->GetAuraDuration()) : -1;
                if (k == kSetupStep)
                {
                    SealsOff(*p);
                    reads["seal"] = EnterSeal(*p, kSealOfTruth) ? 1 : 0;
                    camel->Auras().RemoveAurasDueToSpell(kCensure);
                    HoldWeaponDamage(*p);
                    return;
                }
                if (k >= kFirstSwing && k <= kLastSwing)
                {
                    WhiteHit(*p, *camel);
                    SpellAuraHolder const* fresh = camel->Auras().GetSpellAuraHolder(kCensure, p->GetObjectGuid());
                    reads["max"] = fresh ? int64(fresh->GetAuraMaxDuration()) : -1;
                    Aura const* dot = fresh ? fresh->GetAuraByEffectIndex(EFFECT_INDEX_0) : NULL;
                    reads["rest"] = dot ? int64(dot->GetPeriodicTimer()) : 0;
                    m_rec.Note("swing " + U(k) + ": Censure held " + U(uint32(reads["prev"])) +
                               " stacks before it and " + U(StacksOf(*p, *camel, kCensure)) + " after it");
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " +
                           U(uint32(kSteps)) + ")";
                }
                if (!m_hands || Kept(st, kSetupStep, "seal") != 1)
                {
                    return "INVALID(his two-hander or Seal of Truth did not hold; the notes name which)";
                }
                std::string stacks;
                for (uint32 k = kFirstSwing; k <= kLastSwing; ++k)
                {
                    stacks += (k > kFirstSwing ? "/" : "") + std::to_string(Kept(st, k + 1, "prev"));
                }
                if (TickAmounts(kFirstSwing, kCensure).empty() || TickAmounts(kLastSwing, kCensure).empty())
                {
                    return "INVALID(no tick of Censure was logged in the windows of swing 1 or of swing 5; the "
                           "tick logs of the windows name them)";
                }
                int64 const tick1 = FirstTick(kFirstSwing);
                int64 const tick3 = FirstTick(kFirstSwing + 2);
                int64 const tick4 = FirstTick(kFirstSwing + 3);
                int64 const tick5 = FirstTick(kLastSwing);
                // a tick read as 0 is the engine's amount, not a stage that did not hold: the line reads BUG
                bool const dealt = tick1 > 0 && tick5 > 0;
                bool const x5 = dealt && Near(tick5, 5 * tick1) && Near(tick3, 3 * tick1) && Near(tick4, 4 * tick1);
                int64 const duration = Kept(st, kLastSwing, "max");
                int64 const left = Kept(st, kLeftStep, "left");
                bool const gone = Kept(st, kEndStep, "held") == 0;
                int64 const rest = Kept(st, kLastSwing, "rest");
                bool const carried = rest > 0 && rest < 3000 && duration == 15000 + rest;
                bool const timed = left >= rest + 2500 && left <= rest + 3500;
                std::string const value = "stacks=" + stacks + ",tick=" + std::to_string(tick1) + "/" +
                                          std::to_string(tick5) + ",x5=" + Word(x5) + ",duration=" +
                                          (carried ? std::string("15000+rest") : std::to_string(duration)) +
                                          ",end=" + (gone ? "gone" : "held");
                bool const ok = stacks == "1/2/3/4/5" && x5 && carried && timed && gone;
                std::string const detail =
                    std::string(dealt ? "" : "Censure ticks for 0 (its amount is its coefficient terms, the done step "
                                            "returned the 0 base at once); ") +
                    "Censure stacks to 5 under the swings; its tick at 5 stacks is five times its tick at 1 (" +
                    std::to_string(tick5) + " against " + std::to_string(tick1) + ", the 3 and 4 stack ticks " +
                    std::to_string(tick3) + " and " + std::to_string(tick4) + "); the holder's whole duration " +
                    std::to_string(duration) + " ms and its time left 12 s after the last swing " +
                    std::to_string(left) + " ms (3000 and the " + std::to_string(rest) +
                    " ms to the tick at the swing wanted, a tenth of 5000 either side), and it is gone 19 s after";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// The first tick of Censure in the windows of step `k`: 0 when none came or the tick read 0.
            int64 FirstTick(uint32 k) const
            {
                std::vector<uint32> const ticks = TickAmounts(k, kCensure);
                return ticks.empty() ? 0 : int64(ticks[0]);
            }

            /// Whether `value` is within the stack count (4) of `wanted`: a whole number cut once, either side of the
            /// stacks.
            static bool Near(int64 value, int64 wanted)
            {
                return std::llabs(value - wanted) <= 4;
            }

            static constexpr size_t kSteps = 9;
            /// The time from each step to the next: the setup, the five swings (the first waits for its tick), the
            /// wait to the end of the duration.
            static constexpr uint32 kStepMs[kSteps] = { 500, 3500, 2000, 2000, 2000, 4000, 8000, 7000, 1000 };
            static constexpr uint32 kSetupStep = 0;
            static constexpr uint32 kFirstSwing = 1;
            static constexpr uint32 kLastSwing = 5;
            /// The step 12 s after the last swing, and the step 19 s after it.
            static constexpr uint32 kLeftStep = 7;
            static constexpr uint32 kEndStep = 8;

            bool m_hands = false;
        };
    }

    void RegisterPaladinCensureScenarios(Runner& r)
    {
        r.Register(new PaladinCensure());
    }
}
