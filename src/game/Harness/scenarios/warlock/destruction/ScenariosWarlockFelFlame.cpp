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

#include <cstdlib>
#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosWarlockFelFlame.cpp
 * @brief Fel Flame's scenario: Fel Flame (77799) on his Immolate and his Unstable Affliction, and Incinerate (29722)
 * at an Immolated Camel and at a clean one. Order 1313.
 */

namespace Harness
{
    using namespace WarlockScenarios;

    namespace
    {
        /**
         * S1313 `warlock-fel-flame-incinerate`: Fel Flame (77799) on his Immolate (348) and his Unstable Affliction
         * (30108), and Incinerate (29722) at an Immolated Camel and at a clean one. A level 85 human warlock with Improved
         * Life Tap (talent 11110) so that Affliction is his primary tree (which teaches Unstable Affliction), no spell
         * power staged (his intellect still adds some), Precision and no crit (23434 at -100), so that each hit is a plain
         * one: a roll of Incinerate's base plus the spell-power part of the damage formula; three Camels in a line across
         * his front, ten yards ahead and 15 yards apart: A for Immolate, B for Unstable Affliction and C, clean. His mana
         * is set to its maximum before each cast. Steps, each a wait whose act is named:
         *  1. at 0.3 s: Immolate at A (a cast of 2 s);                       the step lasts 3 s;
         *  2. at 3.3 s: Unstable Affliction at B (a cast of 1.5 s);          the step lasts 3 s;
         *  3. at 6.3 s: Incinerate at A, whose Immolate runs (a cast of 2.5 s, the hit at about 9.3 s, inside the
         *     first Immolate on either build);                               the step lasts 4 s;
         *  4. at 10.3 s: Fel Flame at A, 8 s after the Immolate landed;      the step lasts 2.5 s;
         *  5. at 12.8 s: Fel Flame at B, 8 s after Unstable Affliction landed; the step lasts 2.5 s;
         *  6. at 15.3 s: Incinerate at C, which holds none;                  the step lasts 4 s;
         *  7. at 19.3 s: nothing done; the step marks the end.
         * At the act of each step his Immolate on A and his Unstable Affliction on B are read: the time each has left and
         * its whole duration. A Fel Flame's extension is how much more time its holder has at the next step's act than the
         * step's own act, once the time that passed in between is added back, which the other holder (the one the Fel
         * Flame did not touch) shows: the extension of A's Immolate is its change from step 4's act to step 5's, plus the
         * change of B's Unstable Affliction over the same time, taken off. Both holders are still on at step 6's act on
         * either build (A's first Immolate runs to about 17.3 s, B's Unstable Affliction to about 19.8 s).
         * Each Incinerate hit is the damage log of 29722 in its step's windows. Its first effect rolls its own base at each
         * cast (the scaling row's variance: UnitCombat::CalculateSpellDamage, which `BaseBand` reckons the band of), and the hit
         * is that roll plus the spell-power part of the damage formula, which is read at the act of the cast
         * (UnitCombat::SpellDamageBonusDone of 0 damage: the coefficient's share times the done multiplier, 1 here, no
         * fire modifier being staged) and taken off the hit. So each hit is judged in its own band and the two hits are
         * not compared with each other: one pair cannot tell a sixth from a quarter on every roll, which the unit test
         * of the row does.
         *
         * `felflame`: `felflame=immolate=+<the extension of A's Immolate, ms>,affliction=+<the extension of B's Unstable
         * Affliction, ms>,room=<1 when each holder's time left before its Fel Flame, plus the extension, was within its whole
         * duration, so that the cap was not what stopped it>,incinerate=<the hit at A>/<the hit at C>,more=<the first less
         * the second>,part=<the spell-power part at A>/<at C>,band=<the low>..<the high end of the base roll>`. OK at
         * `immolate=+6000,affliction=+6000,room=1` (the text: "increasing the duration of Immolate or Unstable Affliction
         * by $s2 sec", the second effect 6) and each hit less its part in its band: the hit at C in `band`, the hit at A in
         * `band` with a sixth of each end added ("an additional $/6;s1 Fire damage if the target is affected by an
         * Immolate spell", a sixth of the base roll), each within a point. The master changes neither holder (`+0`) and
         * adds a quarter of the whole hit at the Immolated Camel, whose Immolate runs at the hit: BUG.
         */
        class WarlockFelFlameIncinerate : public WarlockDotsScenario
        {
        public:
            WarlockFelFlameIncinerate() : WarlockDotsScenario("warlock-fel-flame-incinerate", 1313, "felflame") {}

        protected:
            /// Improved Life Tap's first rank (talent 11110, rank index 0): Affliction his primary tree, which teaches
            /// Unstable Affliction and Shadow Mastery. None of the tree's spells he holds carries proc flags.
            std::vector<std::pair<uint32, uint32> > Talents() const override { return { { kImprovedLifeTap, 0 } }; }
            std::vector<uint32> Spells() const override { return { kImmolate, kFelFlame, kIncinerate }; }
            uint32 TargetCount() const override { return 3; }

            std::vector<Step> Steps() const override
            {
                return { WaitAt(kImmolateMs, kCamelA), WaitAt(kAfflictionMs, kCamelB), WaitAt(kIncinerateAMs, kCamelA), WaitAt(kFlameAMs, kCamelA),
                         WaitAt(kFlameBMs, kCamelB), WaitAt(kIncinerateCMs, kCamelC), WaitAt(kEndMs, kCamelA) };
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
                    // 29722: 26 fields, fnv f51bca66
                    { 29722, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1057618919 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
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
                Creature* const a = Get(st.targets[kCamelA]);
                Creature* const b = Get(st.targets[kCamelB]);
                Left(a, kImmolate, reads["leftA"], reads["wholeA"]);
                Left(b, kUnstableAffliction, reads["leftB"], reads["wholeB"]);
                m_rec.Note("his Immolate on A has " + std::to_string(reads["leftA"]) + " of " + std::to_string(reads["wholeA"]) +
                           " ms left; his Unstable Affliction on B " + std::to_string(reads["leftB"]) + " of " + std::to_string(reads["wholeB"]));
                p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                uint32 spell = 0;
                switch (k)
                {
                    case kImmolateStep:     spell = kImmolate; break;
                    case kAfflictionStep:   spell = kUnstableAffliction; break;
                    case kFlameA:
                    case kFlameB:           spell = kFelFlame; break;
                    case kIncinerateA:
                    case kIncinerateC:      spell = kIncinerate; break;
                    default:                break;
                }
                if (!spell)
                {
                    return;
                }
                if (spell == kIncinerate)
                {
                    SpellEntry const* info = sSpellStore.LookupEntry(kIncinerate);
                    int32 low = 0, high = 0;
                    std::string refusal = "no spell row";
                    if (info)
                    {
                        refusal.clear();
                        BaseBand(info, p->getLevel(), low, high, refusal);
                    }
                    reads["part"] = info ? int64(p->Combat().SpellDamageBonusDone(camel, info, 0, SPELL_DIRECT_DAMAGE)) : -1;
                    reads["bandLow"] = low;
                    reads["bandHigh"] = high;
                    reads["banded"] = refusal.empty() ? 1 : 0;
                    reads["immolated"] = Holds(camel, kImmolate);
                    m_rec.Note("Incinerate's spell-power part is " + std::to_string(reads["part"]) + " at the Camel and its base rolls in " +
                               (refusal.empty() ? std::to_string(low) + ".." + std::to_string(high) : "no band (" + refusal + ")") +
                               "; the Camel holds Immolate: " + (reads["immolated"] ? "yes" : "no"));
                }
                reads["cast"] = int64(CastAsHandler(p, spell, camel, uint8(k + 1)));
                m_rec.Note("he casts " + U(spell) + " at the Camel: cast " + U(uint32(reads["cast"])));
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
                ran = ran && Kept(st, kImmolateStep, "cast") == int64(kImmolate) && Kept(st, kAfflictionStep, "cast") == int64(kUnstableAffliction) &&
                      Kept(st, kFlameA, "cast") == int64(kFelFlame) && Kept(st, kFlameB, "cast") == int64(kFelFlame) &&
                      Kept(st, kIncinerateA, "cast") == int64(kIncinerate) && Kept(st, kIncinerateC, "cast") == int64(kIncinerate);

                // The extension a Fel Flame gives: the change in its holder over the step, with the change in the other
                // holder, which nothing touched, taken off.
                int64 const leftA[] = { Kept(st, kFlameA, "leftA"), Kept(st, kFlameB, "leftA"), Kept(st, kIncinerateC, "leftA") };
                int64 const leftB[] = { Kept(st, kFlameA, "leftB"), Kept(st, kFlameB, "leftB"), Kept(st, kIncinerateC, "leftB") };
                bool const held = leftA[0] > 0 && leftA[1] > 0 && leftA[2] > 0 && leftB[0] > 0 && leftB[1] > 0 && leftB[2] > 0;
                int64 const extA = held ? (leftA[1] - leftA[0]) + (leftB[0] - leftB[1]) : 0;
                int64 const extB = held ? (leftB[2] - leftB[1]) + (leftA[1] - leftA[2]) : 0;
                int64 const wholeA = Kept(st, kFlameA, "wholeA");
                int64 const wholeB = Kept(st, kFlameB, "wholeB");
                bool const room = held && leftA[0] + kSeconds * 1000 <= wholeA && leftB[1] + kSeconds * 1000 <= wholeB;
                bool const extended = held && room && extA >= int64(kSeconds) * 1000 - kSlackMs && extA <= int64(kSeconds) * 1000 + kSlackMs &&
                                      extB >= int64(kSeconds) * 1000 - kSlackMs && extB <= int64(kSeconds) * 1000 + kSlackMs;

                // Incinerate: each hit, less the spell-power part read at its cast, in the band of the base's roll: the hit at the
                // clean Camel in the band, the hit at the Immolated one in the band with a sixth of each end added. The hits roll
                // their own bases, so they are not compared with each other.
                std::vector<std::string> const hitsA = HitAmounts(kIncinerateA, kIncinerate);
                std::vector<std::string> const hitsC = HitAmounts(kIncinerateC, kIncinerate);
                bool const logged = hitsA.size() == 1 && hitsC.size() == 1 && hitsA[0].find('c') == std::string::npos &&
                                    hitsC[0].find('c') == std::string::npos;
                int64 const hitA = logged ? std::atoll(hitsA[0].c_str()) : 0;
                int64 const hitC = logged ? std::atoll(hitsC[0].c_str()) : 0;
                int64 const partA = Kept(st, kIncinerateA, "part");
                int64 const partC = Kept(st, kIncinerateC, "part");
                int64 const low = Kept(st, kIncinerateA, "bandLow");
                int64 const high = Kept(st, kIncinerateA, "bandHigh");
                bool const banded = Kept(st, kIncinerateA, "banded") == 1 && Kept(st, kIncinerateC, "banded") == 1 && low > 0 && high >= low;
                int64 const more = hitA - hitC;
                int64 const plainA = hitA - partA;
                int64 const plainC = hitC - partC;
                bool const bonus = logged && banded && partA >= 0 && partC >= 0 && plainA > 0 && plainC > 0 &&
                                   Kept(st, kIncinerateA, "immolated") == 1 && Kept(st, kIncinerateC, "immolated") == 0 &&
                                   InBand(uint32(plainC), uint32(low), uint32(high)) &&
                                   InBand(uint32(plainA), uint32(low + low / kBonusDivisor), uint32(high + high / kBonusDivisor));

                bool const ok = ran && extended && bonus;
                std::string const value = "felflame=immolate=+" + std::to_string(extA) + ",affliction=+" + std::to_string(extB) + ",room=" +
                                          std::string(room ? "1" : "0") + ",incinerate=" + (logged ? std::to_string(hitA) + "/" + std::to_string(hitC)
                                                                                                   : std::string("none")) +
                                          ",more=" + std::to_string(more) + ",part=" + std::to_string(partA) + "/" + std::to_string(partC) +
                                          ",band=" + (banded ? std::to_string(low) + ".." + std::to_string(high) : std::string("none"));
                std::string const detail =
                    "Fel Flame (" + U(kFelFlame) + ") adds " + U(kSeconds) + " s to his Immolate (" + U(kImmolate) + ") and his Unstable Affliction (" +
                    U(kUnstableAffliction) + ") on its target, with room under the whole duration (15 s), and Incinerate (" + U(kIncinerate) +
                    ") at a Camel that holds Immolate hits for its base roll with a sixth of it added, at one that does not for its base roll, "
                    "each less its spell-power part in its own band (within a point); the 3.3.5 code lengthens neither and adds a quarter of the "
                    "whole hit";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kImprovedLifeTap = 11110;   ///< an Affliction talent of the first tier
            static constexpr uint32 kImmolate = 348;
            static constexpr uint32 kUnstableAffliction = 30108;
            static constexpr uint32 kFelFlame = 77799;
            static constexpr uint32 kIncinerate = 29722;
            static constexpr int64 kSeconds = 6;                ///< Fel Flame's second effect
            static constexpr int64 kSlackMs = 100;              ///< the extension is read to a tenth of a second: both holders age together
            static constexpr uint32 kBonusDivisor = 6;          ///< Incinerate's "$/6;s1"
            static constexpr uint32 kImmolateMs = 3000;
            static constexpr uint32 kAfflictionMs = 3000;
            static constexpr uint32 kFlameAMs = 2500;
            static constexpr uint32 kFlameBMs = 2500;
            static constexpr uint32 kIncinerateAMs = 4000;
            static constexpr uint32 kIncinerateCMs = 4000;
            static constexpr uint32 kEndMs = 1000;
            static constexpr size_t kSteps = 7;
            static constexpr uint32 kCamelA = 0;
            static constexpr uint32 kCamelB = 1;
            static constexpr uint32 kCamelC = 2;
            static constexpr uint32 kImmolateStep = 0;
            static constexpr uint32 kAfflictionStep = 1;
            static constexpr uint32 kIncinerateA = 2;
            static constexpr uint32 kFlameA = 3;
            static constexpr uint32 kFlameB = 4;
            static constexpr uint32 kIncinerateC = 5;

            /// A wait of `ms` at the Camel of index `camel`.
            static Step WaitAt(uint32 ms, uint32 camel)
            {
                Step step = Wait(ms);
                step.target = camel;
                return step;
            }

            /// The band Incinerate's base rolls in at `level`, as UnitCombat::CalculateSpellDamage reckons it: the scaling row's
            /// coefficient times the gtSpellScaling value of its class and level, its integer, then half of the same
            /// product times the row's variance (its integer) either side. Above the row's cast-time and nerf levels only,
            /// where the scaling multiplier is 1; `refusal` says why otherwise.
            static void BaseBand(SpellEntry const* info, uint32 level, int32& low, int32& high, std::string& refusal)
            {
                SpellScalingEntry const* scaling = info->GetSpellScaling();
                if (!scaling || !scaling->Coefficient[0])
                {
                    refusal = "no SpellScaling row with an effect 0 coefficient";
                    return;
                }
                if (level < scaling->CastTimeMaxLevel || level < scaling->NerfMaxLevel)
                {
                    refusal = "level " + U(level) + " is below the scaling row's levels";
                    return;
                }
                uint32 const row = int32(scaling->Class) == -1 ? uint32(MAX_CLASSES - 1) : scaling->Class - 1;
                GtSpellScalingEntry const* gt = sGtSpellScalingStore.LookupEntry(row * GT_MAX_LEVEL + level - 1);
                if (!gt)
                {
                    refusal = "no gtSpellScaling value for class " + U(scaling->Class) + " at level " + U(level);
                    return;
                }
                int32 const points = int32(scaling->Coefficient[0] * gt->value);
                int32 const random = int32(scaling->Coefficient[0] * gt->value * scaling->Variance[0]);
                low = points - random / 2;
                high = points + random / 2;
            }

            /// The time `spell`'s holder on `unit` has left and its whole duration, in ms; -1 and -1 when `unit` holds
            /// none, or its holder no periodic aura.
            static void Left(Unit* unit, uint32 spell, int64& left, int64& whole)
            {
                int32 period = 0, timer = 0, duration = 0, maxDuration = 0;
                if (PeriodicOf(unit, spell, period, timer, duration, maxDuration))
                {
                    left = duration;
                    whole = maxDuration;
                }
                else
                {
                    left = -1;
                    whole = -1;
                }
            }
        };
    }

    void RegisterWarlockFelFlameScenarios(Runner& r)
    {
        r.Register(new WarlockFelFlameIncinerate());
    }
}
