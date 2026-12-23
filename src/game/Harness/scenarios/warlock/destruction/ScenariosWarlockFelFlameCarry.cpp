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

#include "Harness/StagedWarlockScenario.h"
#include "Harness/scenarios/warlock/WarlockScenarioHelpers.h"

#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosWarlockFelFlameCarry.cpp
 * @brief Fel Flame's lengthening of a damage over time that has its next tick due: his Unstable Affliction and his
 * Immolate lengthened up to the whole duration plus the time to the next tick. Order 1393.
 */

namespace Harness
{
    using namespace WarlockScenarios;

    namespace
    {
        /**
         * S1393 `warlock-fel-flame-carry`: Fel Flame (77799) at a damage over time whose next tick is due. The retail
         * 4.3.4 sniff (build 15595) shows Unstable Affliction sent again after a Fel Flame with its whole duration
         * and its time left both 15 s plus the time to its next tick less the time it had left over the whole
         * (15,006 + 83 - 62 = 15,027 seen as 15,025, and 15,006 + 1,326 - 47 = 16,285 seen as 16,281), Immolate the
         * same (14,050 + 905 - 406 = 14,549 seen as 14,554), and the ticks keep their amounts. A level 85 human warlock
         * with Improved Life Tap (talent 11110) so that Affliction is his primary tree (which teaches Unstable
         * Affliction), no haste (the ticks are 3000 ms), Precision and no crit, three Camels in a line across his
         * front: B for the first Unstable Affliction, A for Immolate, C for the second Unstable Affliction. His mana is
         * set to its maximum before each cast. Steps, each a wait whose act is named (a Fel Flame is instant, its
         * global cooldown 1.5 s):
         *  1. Unstable Affliction at B (a cast of 1.5 s);                                        the step lasts 2.7 s;
         *  2. B's holder read, then Fel Flame at B, about 13.8 s left, its next tick 1.8 s away;  the step lasts 1.6 s;
         *  3. B's holder read again, then Immolate at A (a cast of 2 s);                         the step lasts 3.0 s;
         *  4. A's holder read, then Fel Flame at A, about 14.0 s left;                           the step lasts 1.6 s;
         *  5. A's holder read again;                                                             the step lasts 11.5 s;
         *  6. Unstable Affliction at C, after B's has run out;                                   the step lasts 11.5 s;
         *  7. C's holder read, then Fel Flame at C, about 5.0 s left;                            the step lasts 1.6 s;
         *  8. C's holder read again;                                                             the step lasts 1.0 s.
         * A holder's time left and whole duration before the Fel Flame (L0, M0) and the time to its next tick (T0) are
         * read in the act that casts it, and its time left, whole duration and time to its next tick (L1, M1, T1) in
         * the act after. The read lag is e = T0 - T1 taken modulo the period (under one period here), and the time
         * left the Fel Flame gave the holder is L1 + e. The Fel Flame adds the smaller of the six seconds and the cap,
         * the whole duration plus T0 less L0.
         *
         * `felflamecarry`: `felflamecarry=ua=<left>/<max>/<ticks>,immolate=<left>/<max>,short=<left>/<max>`, each
         * `left` the time left the Fel Flame gave the holder (L1 + e), each `max` the holder's whole duration after it
         * (M1), both to the nearest 100 ms, and `ticks` the ticks of B's Unstable Affliction in steps 1 to 5, to its
         * end. OK when each `left` is L0 plus the smaller of the six seconds and the cap (within 200 ms), each `max`
         * the larger of M0 and that `left` (up to 600 ms short for the time the hit took) and the ticks are all the
         * whole periods of the age at the hit plus that `left` (the tick that falls on the end counted). The whole
         * duration shown is the time left at the hit, so it falls short of the `left` by the Fel Flame's flight (about
         * 300 ms to B, 500 ms to A and C). About: `ua=16800/16500/6` (13.8 s left with 1.8 s to the tick), Immolate at
         * about 14.0 s left, 2.0 s to the tick: `immolate=17000/16500`; Unstable Affliction at 5.0 s left:
         * `short=11000/15000`. The master stops each at the whole duration and loses the due tick; its `left` reckons back
         * to the read before the hit: `ua=15300/15000/5,immolate=15500/15000,short=11000/15000` (BUG).
         */
        class WarlockFelFlameCarry : public WarlockDotsScenario
        {
        public:
            WarlockFelFlameCarry() : WarlockDotsScenario("warlock-fel-flame-carry", 1393, "felflamecarry") {}

        protected:
            /// Improved Life Tap's first rank (talent 11110, rank index 0): Affliction his primary tree, which teaches
            /// Unstable Affliction and Shadow Mastery. None of the tree's spells he holds carries proc flags.
            std::vector<std::pair<uint32, uint32> > Talents() const override { return { { kImprovedLifeTap, 0 } }; }
            std::vector<uint32> Spells() const override { return { kImmolate, kFelFlame }; }
            uint32 TargetCount() const override { return 3; }

            std::vector<Step> Steps() const override
            {
                return { WaitAt(kLandMs, kCamelB), WaitAt(kGcdMs, kCamelB), WaitAt(kImmolateMs, kCamelA), WaitAt(kGcdMs, kCamelA),
                         WaitAt(kOutlastMs, kCamelA), WaitAt(kSecondMs, kCamelC), WaitAt(kGcdMs, kCamelC), WaitAt(kEndMs, kCamelC) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return {
                    // 348: 72 fields, fnv 2c9c775e
                    { 348, { { "eff0.present", 1 }, { "eff0.Effect", 77 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 2 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectBonusCoefficient", 1046562734 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 3 }, { "eff2.EffectAuraPeriod", 3000 }, { "eff2.EffectBasePoints", 1 }, { "eff2.EffectBonusCoefficient", 1043609944 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
                    // 30108: 49 fields, fnv b5d76f6a
                    { 30108, { { "eff0.present", 1 }, { "eff0.Effect", 77 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 3 }, { "eff1.EffectAuraPeriod", 3000 }, { "eff1.EffectBasePoints", 110 }, { "eff1.EffectBonusCoefficient", 1045220557 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 77799: 49 fields, fnv 2e663bf0
                    { 77799, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1050320830 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 77 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 87339: 26 fields, fnv d2f9b333
                    { 87339, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 32 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 18182: 26 fields, fnv 9082b969
                    { 18182, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 262144 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 13843: 49 fields, fnv c66a1548
                    { 13843, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 54 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 55 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 23434: 26 fields, fnv 6bb46cc2
                    { 23434, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 57 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                };
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || atRead)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                reads["ran"] = 1;
                p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                uint32 spell = 0;
                uint32 hold = 0;
                uint32 holdOn = 0;      // the Camel that holds `hold`: step 3 casts at A while B's holder is read
                switch (k)
                {
                    case 0:     spell = kUnstableAffliction; break;
                    case 1:     spell = kFelFlame; hold = kUnstableAffliction; holdOn = kCamelB; break;
                    case 2:     spell = kImmolate; hold = kUnstableAffliction; holdOn = kCamelB; break;
                    case 3:     spell = kFelFlame; hold = kImmolate; holdOn = kCamelA; break;
                    case 4:     hold = kImmolate; holdOn = kCamelA; break;
                    case 5:     spell = kUnstableAffliction; break;
                    case 6:     spell = kFelFlame; hold = kUnstableAffliction; holdOn = kCamelC; break;
                    case 7:     hold = kUnstableAffliction; holdOn = kCamelC; break;
                    default:    break;
                }
                if (hold)
                {
                    int32 period = 0, timer = 0, duration = 0, maxDuration = 0;
                    Creature* const holder = holdOn < st.targets.size() ? Get(st.targets[holdOn]) : NULL;
                    bool const held = PeriodicOf(holder, hold, period, timer, duration, maxDuration);
                    reads["held"] = held ? 1 : 0;
                    reads["period"] = held ? period : 0;
                    reads["timer"] = held ? timer : 0;
                    reads["left"] = held ? duration : -1;
                    reads["max"] = held ? maxDuration : -1;
                    m_rec.Note("his " + U(hold) + " on the Camel: " +
                               (held ? std::to_string(duration) + " of " + std::to_string(maxDuration) + " ms left, " + std::to_string(timer) +
                                       " ms to its next tick of " + std::to_string(period)
                                     : std::string("not held")));
                }
                if (spell)
                {
                    reads["cast"] = int64(CastAsHandler(p, spell, camel, uint8(k + 1)));
                    m_rec.Note("he casts " + U(spell) + " at the Camel: cast " + U(uint32(reads["cast"])));
                }
            }

            std::string Own(St const& st) const override
            {
                if (st.steps.size() != kSteps)
                {
                    return "BUG(" + U(st.steps.size()) + " steps, " + U(uint32(kSteps)) + " wanted)";
                }
                bool ran = true;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    ran = ran && Kept(st, k, "ran") == 1;
                }
                ran = ran && Kept(st, 0, "cast") == int64(kUnstableAffliction) && Kept(st, 1, "cast") == int64(kFelFlame) &&
                      Kept(st, 2, "cast") == int64(kImmolate) && Kept(st, 3, "cast") == int64(kFelFlame) &&
                      Kept(st, 5, "cast") == int64(kUnstableAffliction) && Kept(st, 6, "cast") == int64(kFelFlame);

                Carry const ua = Reckon(st, 1, 2);
                Carry const immolate = Reckon(st, 3, 4);
                Carry const shortOne = Reckon(st, 6, 7);
                int64 ticks = 0;
                for (uint32 k = 0; k <= kOutlastStep; ++k)
                {
                    ticks += int64(TickAmounts(k, kUnstableAffliction).size());
                }
                int64 const wantedTicks = ua.ok ? (ua.age + ua.wantedLeft + kTickSlackMs) / ua.period : -1;

                bool const ok = ran && ua.ok && immolate.ok && shortOne.ok && ticks == wantedTicks;
                std::string const value = "felflamecarry=ua=" + std::to_string(Round(ua.left)) + "/" + std::to_string(Round(ua.max)) + "/" +
                                          std::to_string(ticks) + ",immolate=" + std::to_string(Round(immolate.left)) + "/" +
                                          std::to_string(Round(immolate.max)) + ",short=" + std::to_string(Round(shortOne.left)) + "/" +
                                          std::to_string(Round(shortOne.max));
                std::string const detail =
                    "Fel Flame (" + U(kFelFlame) + ") adds " + U(uint32(kSeconds)) + " s to his Unstable Affliction (" + U(kUnstableAffliction) +
                    ") and his Immolate (" + U(kImmolate) + ") up to the whole duration plus the time to the holder's next tick, the whole "
                    "duration shown becoming the time left and the due tick kept (6 ticks of the first Unstable Affliction); a holder far "
                    "from its end takes the whole six seconds; the 3.3.5 code stops each at the whole duration and loses the last tick";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kImprovedLifeTap = 11110;   ///< an Affliction talent of the first tier
            static constexpr uint32 kImmolate = 348;
            static constexpr uint32 kUnstableAffliction = 30108;
            static constexpr uint32 kFelFlame = 77799;
            static constexpr int64 kSeconds = 6;                ///< Fel Flame's second effect
            static constexpr int64 kLeftSlackMs = 200;          ///< the time left Fel Flame gave, read to the update
            /// The whole duration shown, less the time its hit took: Fel Flame flies at 38 yd/s, 263 ms to B at 10 yd and
            /// 474 ms to A and C at 18 yd, plus a 50 ms tick.
            static constexpr int64 kMaxSlackMs = 600;
            static constexpr int64 kTickSlackMs = 100;
            static constexpr uint32 kLandMs = 2700;             ///< the first Unstable Affliction lands at 1.5 s: 1.2 s old at the Fel Flame
            static constexpr uint32 kGcdMs = 1600;              ///< a Fel Flame's global cooldown, and the read lag
            static constexpr uint32 kImmolateMs = 3000;         ///< Immolate lands at 2.0 s: 1.0 s old at the Fel Flame
            static constexpr uint32 kOutlastMs = 11500;         ///< until the first Unstable Affliction has run out
            static constexpr uint32 kSecondMs = 11500;          ///< the second lands at 1.5 s and is 10 s old at the Fel Flame
            static constexpr uint32 kEndMs = 1000;
            static constexpr size_t kSteps = 8;
            static constexpr uint32 kOutlastStep = 4;
            static constexpr uint32 kCamelA = 0;
            static constexpr uint32 kCamelB = 1;
            static constexpr uint32 kCamelC = 2;

            /// What one Fel Flame did to a holder, from the reads before it and after it.
            struct Carry
            {
                bool ok = false;
                int64 left = 0;             ///< the time left the Fel Flame gave it: L1 + e
                int64 max = 0;              ///< its whole duration after it: M1
                int64 wantedLeft = 0;       ///< L0 plus the smaller of the six seconds and the cap
                int64 age = 0;              ///< M0 - L0, before the hit
                int64 period = 3000;
            };

            /// The Carry of the Fel Flame whose pre-read is step `before`'s and whose post-read is step `after`'s.
            static Carry Reckon(St const& st, uint32 before, uint32 after)
            {
                Carry carry;
                if (Kept(st, before, "held") != 1 || Kept(st, after, "held") != 1)
                {
                    return carry;
                }
                int64 const l0 = Kept(st, before, "left");
                int64 const m0 = Kept(st, before, "max");
                int64 const t0 = Kept(st, before, "timer");
                int64 const l1 = Kept(st, after, "left");
                int64 const m1 = Kept(st, after, "max");
                int64 const t1 = Kept(st, after, "timer");
                int64 const period = Kept(st, before, "period");
                if (period <= 0 || l0 <= 0 || l1 <= 0 || m0 <= 0 || m1 <= 0)
                {
                    return carry;
                }
                int64 const lag = ((t0 - t1) % period + period) % period;
                int64 const cap = m0 + t0 - l0;
                int64 const room = cap > 0 ? cap : 0;
                int64 const added = room < kSeconds * 1000 ? room : kSeconds * 1000;
                carry.period = period;
                carry.age = m0 - l0;
                carry.left = l1 + lag;
                carry.max = m1;
                carry.wantedLeft = l0 + added;
                int64 const wantedMax = m0 > carry.wantedLeft ? m0 : carry.wantedLeft;
                carry.ok = added > 0 && carry.left >= carry.wantedLeft - kLeftSlackMs && carry.left <= carry.wantedLeft + kLeftSlackMs &&
                           carry.max <= wantedMax && carry.max >= wantedMax - kMaxSlackMs;
                return carry;
            }

            /// `value` to the nearest 100 ms, the way the record prints a time.
            static int64 Round(int64 value)
            {
                return value >= 0 ? (value + 50) / 100 * 100 : -((-value + 50) / 100 * 100);
            }

            /// A wait of `ms` at the Camel of index `camel`.
            static Step WaitAt(uint32 ms, uint32 camel)
            {
                Step step = Wait(ms);
                step.target = camel;
                return step;
            }
        };
    }

    void RegisterWarlockFelFlameCarryScenarios(Runner& r)
    {
        r.Register(new WarlockFelFlameCarry());
    }
}
