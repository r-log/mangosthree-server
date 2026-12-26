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

#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosStackRefresh.cpp
 * @brief The scenario of a stacking periodic aura its caster applies again (2006): Censure cast five times 2 s apart
 * keeps its tick schedule, lasts its whole duration and the rest of the running tick after each application, and each
 * application starts the holder's tick count again.
 */

namespace Harness
{
    using namespace PaladinScenarios;

    namespace
    {
        /// The fingerprints of what scenario 2006 casts: Censure (31803), which PaladinPrints holds already, with the
        /// seals and the auras of the staged paladin.
        std::vector<SpellPrint> const& StackRefreshPrints()
        {
            static std::vector<SpellPrint> const prints = PaladinPrints();
            return prints;
        }

        /**
         * S2006 `aura-stack-refresh`: a level 85 human paladin with no talents and 155 haste rating (155 / 128.057 at
         * level 85 is 1.2104 percent: Censure's 3000 ms period reads 2964 ms, as the retail 4.3.4 sniff (build 15595,
         * 2012-05-28) shows between its ticks, and its 15000 ms duration is cut to five of them, 14820 ms), and a Camel
         * three yards ahead. Fifty-two steps 500 ms apart; at steps 0, 4, 8, 12 and 16 (0, 2, 4, 6 and 8 s) he casts
         * Censure (31803: a periodic Holy damage aura, five stacks) at the Camel by call as a triggered cast, its hit
         * made certain by the fixture's forced clean hit (Censure's damage class is melee, DefenseType 2, so its hit is
         * the special-attack roll, UnitCombat::MeleeSpellHitResult, not the magic one). Each act reads the Camel's
         * holder before the cast and after it: the time to the next tick (Aura::GetPeriodicTimer), the ticks dealt
         * (Aura::GetAuraTicks), the ticks over the holder's duration (Aura::GetAuraMaxTicks, the count a script
         * reads) and the holder's time left. The time the holder has run at an act is the sum of the durations it
         * lost between the acts, and the next tick falls at that time plus the timer; a tick has fallen between two
         * acts when that time moved.
         *
         * `stack`: `gaps=<the milliseconds between each two ticks>,count=<the ticks the holder reports over its
         * duration at the last application>,remainingAtBump=<the ticks it reports left at the last application: its
         * count less the ticks dealt>,endsAt=<the milliseconds from the last application to the last tick>`. OK at
         * `gaps=2964/2964/2964/2964/2964/2964/2964,count=6,remainingAtBump=6,endsAt=15712`: the ticks keep their phase
         * through every application (the next one still falls one period after the last), each application makes the
         * holder last its 14820 ms and the time to that tick (892 ms at the fifth), and starts the count again, so six
         * ticks are left at the bump and the sixth falls at the holder's end. A holder refreshed to 14820 ms alone
         * reads `gaps=2964/2964/2964/2964/2964/2964,count=5,remainingAtBump=5,endsAt=12748` (BUG).
         */
        class AuraStackRefresh : public PaladinProofScenario
        {
        public:
            AuraStackRefresh() : PaladinProofScenario("aura-stack-refresh", 2006, "stackRefresh") {}

        protected:
            /// The haste rating that gives Censure's 2964 ms period (see the class comment).
            int32 HasteRating() const override { return kHasteRating; }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    steps.push_back(Wait(kStepMs));
                }
                return steps;
            }

            std::vector<SpellPrint> Prints() const override { return StackRefreshPrints(); }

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
                ReadHolder(reads, "pre", *p, *camel);
                if (!IsCastStep(k))
                {
                    CopyReads(reads, "pre", "post");
                    return;
                }
                // Censure is a melee-class spell (DefenseType 2): its hit is the special-attack roll
                ForceCleanHit(*p);
                p->CastSpell(camel, kCensure, true);
                DropForced();
                ReadHolder(reads, "post", *p, *camel);
                m_rec.Note("Censure cast " + std::to_string(CastNumber(k)) + ": stack " + std::to_string(reads["postStacks"]) +
                           ", ticks dealt " + std::to_string(reads["postTicks"]) + " (" + std::to_string(reads["preTicks"]) +
                           " before the cast), ticks over its duration " + std::to_string(reads["postMax"]) +
                           ", time to the next tick " + std::to_string(reads["postTimer"]) + " ms (" +
                           std::to_string(reads["preTimer"]) + " before the cast)");
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                // every cast was taken: the holder is on the Camel after it, its stack one more each time
                bool staged = true;
                for (uint32 n = 0; n < kCasts; ++n)
                {
                    uint32 const k = n * kCastEvery;
                    staged = staged && Kept(st, k, "postHas") == 1 && Kept(st, k, "postStacks") == int64(n + 1) &&
                             Kept(st, k, "period") == kPeriod;
                }
                if (!staged)
                {
                    return "INVALID(a cast of Censure did not put its holder on the Camel with one stack more, or its period is not " +
                           U(uint32(kPeriod)) + " ms: the notes name each cast)";
                }

                // the holder's own clock: the time the holder has run at each act, from the durations it lost
                std::vector<int64> clock(kSteps, -1);
                clock[0] = 0;
                for (uint32 k = 1; k < kSteps; ++k)
                {
                    if (clock[k - 1] >= 0 && Kept(st, k - 1, "postHas") == 1 && Kept(st, k, "preHas") == 1)
                    {
                        clock[k] = clock[k - 1] + (Kept(st, k - 1, "postDur") - Kept(st, k, "preDur"));
                    }
                }
                // the time of each tick: the next tick the timer named at the act before it, when the next act names
                // the one after
                std::vector<int64> ticks;
                for (uint32 k = 0; k + 1 < kSteps; ++k)
                {
                    if (clock[k] < 0 || clock[k + 1] < 0 || Kept(st, k, "postHas") != 1 || Kept(st, k + 1, "postHas") != 1)
                    {
                        continue;
                    }
                    int64 const was = clock[k] + Kept(st, k, "postTimer");
                    int64 const next = clock[k + 1] + Kept(st, k + 1, "postTimer");
                    if (next != was)
                    {
                        ticks.push_back(was);
                    }
                }
                // the tick the holder's end deals shows no later timer: it is the one due within the time left at the
                // last act that found the holder
                for (uint32 k = 0; k + 1 < kSteps; ++k)
                {
                    if (clock[k] >= 0 && Kept(st, k, "postHas") == 1 && Kept(st, k + 1, "preHas") == 0 &&
                        Kept(st, k, "postTimer") <= Kept(st, k, "postDur"))
                    {
                        ticks.push_back(clock[k] + Kept(st, k, "postTimer"));
                    }
                }
                std::vector<int64> gaps;
                for (size_t i = 1; i < ticks.size(); ++i)
                {
                    gaps.push_back(ticks[i] - ticks[i - 1]);
                }

                // the bumps: the ticks reported left at each, and whether the running timer was kept through it
                std::vector<int64> left;
                bool phase = true;
                bool held = true;
                bool carried = true;
                int64 const plain = Kept(st, 0, "postWhole");
                for (uint32 n = 1; n < kCasts; ++n)
                {
                    uint32 const k = n * kCastEvery;
                    int64 const reported = Kept(st, k, "postMax");
                    int64 const dealt = Kept(st, k, "postTicks");
                    left.push_back(reported > dealt ? reported - dealt : 0);
                    phase = phase && Kept(st, k, "postTimer") == Kept(st, k, "preTimer");
                    // the whole duration of the first application and the time to the next tick, never more
                    carried = carried && Kept(st, k, "postWhole") == plain + Kept(st, k, "postTimer");
                    // the ticks the refreshed duration holds from the running timer
                    held = held && left.back() == HoldsFrom(Kept(st, k, "postWhole"), kPeriod, Kept(st, k, "postTimer"));
                }
                uint32 const last = (kCasts - 1) * kCastEvery;
                int64 const count = Kept(st, last, "postMax");
                int64 const remaining = left.empty() ? -1 : left.back();
                int64 const whole = Kept(st, last, "postWhole");
                int64 const endsAt = ticks.empty() || clock[last] < 0 ? -1 : ticks.back() - clock[last];
                bool allEqual = !gaps.empty();
                for (int64 gap : gaps)
                {
                    allEqual = allEqual && gap == kPeriod;
                }
                bool const goneAtEnd = Kept(st, kSteps - 1, "preHas") == 0;

                std::string const value = "gaps=" + Slashed(gaps) + ",count=" + std::to_string(count) + ",remainingAtBump=" +
                                          std::to_string(remaining) + ",endsAt=" + std::to_string(endsAt);
                bool const ok = allEqual && gaps.size() + 1 == ticks.size() &&
                                count == HoldsFrom(plain, kPeriod, kPeriod) + 1 && held && carried && phase &&
                                endsAt == whole && goneAtEnd;
                std::string const detail =
                    std::to_string(ticks.size()) + " ticks fell, each " + std::to_string(kPeriod) + " ms after the one before "
                    "when the line is OK; the running timer was kept through each of the four bumps: " + Word(phase) +
                    "; the ticks reported left at the four bumps: " + Slashed(left) + ", each the ticks the refreshed duration of " +
                    std::to_string(whole) + " ms holds from the running timer: " + Word(held) +
                    "; each bump made it last " +
                    std::to_string(plain) + " ms and the time to the next tick: " + Word(carried) +
                    "; the holder was gone at the end: " + Word(goneAtEnd);
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// The Camel's holder of Censure cast by the paladin, and its aura at effect 0; NULL when none.
            static Aura* CensureAura(Player& p, Creature& camel, SpellAuraHolder*& holder)
            {
                holder = camel.Auras().GetSpellAuraHolder(kCensure, p.GetObjectGuid());
                return holder && !holder->IsDeleted() ? holder->GetAuraByEffectIndex(EFFECT_INDEX_0) : NULL;
            }

            /// What the Camel's holder of Censure holds, kept under `prefix`: `Has` (1 or 0), then `Dur` (the time it
            /// has left), `Whole` (its maximum duration), `Timer` (the time to the next tick), `Ticks` (the ticks
            /// dealt), `Max` (the ticks over its duration) and `Stacks`, and the aura's period as `period`.
            static void ReadHolder(std::map<std::string, int64>& reads, std::string const& prefix, Player& p, Creature& camel)
            {
                SpellAuraHolder* holder = NULL;
                Aura* aura = CensureAura(p, camel, holder);
                reads[prefix + "Has"] = aura ? 1 : 0;
                if (!aura)
                {
                    return;
                }
                reads[prefix + "Dur"] = holder->GetAuraDuration();
                reads[prefix + "Whole"] = holder->GetAuraMaxDuration();
                reads[prefix + "Timer"] = aura->GetPeriodicTimer();
                reads[prefix + "Ticks"] = aura->GetAuraTicks();
                reads[prefix + "Max"] = aura->GetAuraMaxTicks();
                reads[prefix + "Stacks"] = holder->GetStackAmount();
                reads["period"] = int64(aura->GetModifier()->periodictime);
            }

            /// Every read kept under `from` kept under `to` as well.
            static void CopyReads(std::map<std::string, int64>& reads, std::string const& from, std::string const& to)
            {
                for (char const* name : { "Has", "Dur", "Whole", "Timer", "Ticks", "Max", "Stacks" })
                {
                    std::map<std::string, int64>::const_iterator i = reads.find(from + name);
                    if (i != reads.end())
                    {
                        reads[to + name] = i->second;
                    }
                }
            }

            /// The ticks a duration holds when its first tick falls `delay` after its start and each one `period`
            /// after the one before (Spells::TickCount, PeriodicTiming.h): `(duration - delay) / period + 1`.
            static int64 HoldsFrom(int64 duration, int64 period, int64 delay)
            {
                return period <= 0 || duration <= 0 || duration < delay ? 0 : (duration - delay) / period + 1;
            }

            static bool IsCastStep(uint32 k) { return k % kCastEvery == 0 && k / kCastEvery < kCasts; }
            static uint32 CastNumber(uint32 k) { return k / kCastEvery + 1; }

            static constexpr uint32 kCensure = 31803;
            static constexpr int32 kHasteRating = 155;      ///< 1.2104 percent at level 85: 3000 ms read 2964 ms
            static constexpr int64 kPeriod = 2964;          ///< the retail sniff's gap between Censure's ticks
            static constexpr uint32 kStepMs = 500;
            static constexpr uint32 kCastEvery = 4;         ///< a cast each 2000 ms: every fourth step
            static constexpr uint32 kCasts = 5;
            static constexpr size_t kSteps = 52;
        };
    }

    void RegisterStackRefreshScenarios(Runner& r)
    {
        r.Register(new AuraStackRefresh());
    }
}
