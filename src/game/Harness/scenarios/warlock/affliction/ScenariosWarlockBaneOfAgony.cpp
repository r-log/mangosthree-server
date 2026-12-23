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
#include "Harness/scenarios/warlock/WarlockSpecProofHelpers.h"

#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosWarlockBaneOfAgony.cpp
 * @brief Bane of Agony's scenario: its ramp, cast twice at the Camel, the second time with Glyph of Bane of Agony.
 * Orders 1311 and 1424 (Doom and Gloom's crit modifiers).
 */

namespace Harness
{
    using namespace WarlockScenarios;

    namespace
    {
        /**
         * S1311 `warlock-bane-of-agony`: Bane of Agony (980) cast twice at the Camel ten yards ahead by a level 85 human
         * warlock with no talents, spell power 3000 and no crit (23434 at -100), so that each tick is a plain one: the
         * first time as it is, the second with Glyph of Bane of Agony (56241, put on him by call), which adds 4 s. The
         * aura ticks every 2 s, twelve ticks in 24 s and fourteen in 28 s; his mana is set to its maximum before each
         * cast, which is the cast handler's (CastAsHandler). Steps, each a wait whose act is named:
         *  1. at 0.3 s: Agony at the Camel; the step lasts 26 s, past its last tick;
         *  2. at 26.3 s: the glyph put on him, then Agony again; the step lasts 30 s;
         *  3. at 56.3 s: nothing done; the step marks the end.
         *
         * `agony`: `agony=ticks=<ticks of 980 in step 1>/<in step 2>,first=<tick 1>,middle=<tick 5>,last=<tick 12>,sum=<the
         * twelve ticks added>/<twelve middle ticks>,ratio=<the last over the first, in hundredths>,glyph=<ticks 13 and
         * 14 joined by +>/<step 2's tick 5>,whole=<the holder's whole duration in step 1>/<in step 2>`. OK when Agony makes
         * twelve ticks and then fourteen of the whole durations 24000 and 28000, and in each run ticks 5 to 8 are equal
         * (the middle tick), ticks 1 to 4 are 10/11 of it and ticks 9 to 14 are 12/11 of it, each within a point (the
         * sniff's runs, 442 / 487 / 532 and 747 / 822 / 897), the twelve ticks add up to twelve middle ticks within 8
         * points and the last over the first is 1.2. The master halves the first four and grows the next four by half
         * (the last over the first 3.0): BUG.
         */
        class WarlockBaneOfAgony : public WarlockDotsScenario
        {
        public:
            WarlockBaneOfAgony() : WarlockDotsScenario("warlock-bane-of-agony", 1311, "agony") {}

        protected:
            std::vector<uint32> Spells() const override { return { kBaneOfAgony }; }
            int32 SpellPower() const override { return kSpellPower; }

            std::vector<Step> Steps() const override
            {
                return { Wait(kRunMs), Wait(kGlyphRunMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return {
                    // 980: 49 fields, fnv 1bdfccfd
                    { 980, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 2000 }, { "eff0.EffectBasePoints", 7 }, { "eff0.EffectBonusCoefficient", 1035221336 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 56241: 26 fields, fnv f4256831
                    { 56241, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 4000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.EffectSpellClassMask.Flags", 1024 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 13843: 49 fields, fnv c66a1548
                    { 13843, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 54 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 55 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 23434: 26 fields, fnv 6bb46cc2
                    { 23434, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 57 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                };
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (atRead)
                {
                    reads["read"] = 1;
                    reads["maxMs"] = HolderDuration(camel, kBaneOfAgony);
                    m_rec.Note("his Agony on the Camel: " + HolderOf(camel, kBaneOfAgony) + ", whole duration " +
                               std::to_string(reads["maxMs"]) + " ms");
                    return;
                }
                reads["ran"] = 1;
                if (k == kRun || k == kGlyphRun)
                {
                    if (k == kGlyphRun)
                    {
                        PutAura(p, kGlyph);
                        reads["glyph"] = Holds(p, kGlyph);
                        m_rec.Note("Glyph of Bane of Agony (" + U(kGlyph) + ") put on him by call: " + (reads["glyph"] ? "held" : "not held"));
                    }
                    reads["held"] = Holds(camel, kBaneOfAgony);
                    p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                    reads["cast"] = int64(CastAsHandler(p, kBaneOfAgony, camel, uint8(k + 1)));
                    m_rec.Note("he casts Agony with " + std::string(reads["held"] ? "one on the Camel" : "none on the Camel") + ": cast " +
                               U(uint32(reads["cast"])));
                }
            }

            std::string Own(St const& st) const override
            {
                if (st.steps.size() != kSteps)
                {
                    return "BUG(" + U(st.steps.size()) + " steps, " + U(uint32(kSteps)) + " wanted)";
                }
                bool const ran = Kept(st, kRun, "ran") == 1 && Kept(st, kGlyphRun, "ran") == 1 && Kept(st, kRun, "cast") == int64(kBaneOfAgony) &&
                                 Kept(st, kGlyphRun, "cast") == int64(kBaneOfAgony) && Kept(st, kRun, "held") == 0 &&
                                 Kept(st, kGlyphRun, "held") == 0 && Kept(st, kGlyphRun, "glyph") == 1;
                std::vector<uint32> const run = TickAmounts(kRun, kBaneOfAgony);
                std::vector<uint32> const glyph = TickAmounts(kGlyphRun, kBaneOfAgony);
                int64 const maxFirst = Kept(st, kRun, "maxMs");
                int64 const maxSecond = Kept(st, kGlyphRun, "maxMs");

                bool const shaped = run.size() == kTicks && glyph.size() == kGlyphTicks;
                uint64 const middle = run.size() > kMiddleTick ? run[kMiddleTick] : 0;
                uint64 const glyphMiddle = glyph.size() > kMiddleTick ? glyph[kMiddleTick] : 0;
                uint64 sum = 0;
                for (uint32 tick : run)
                {
                    sum += tick;
                }

                // each run: ticks 5 to 8 the middle one, 1 to 4 its 10/11 and 9 on its 12/11, each within a point
                auto ramped = [](std::vector<uint32> const& ticks, uint64 mid)
                {
                    bool good = mid > 0;
                    for (size_t i = 0; good && i < ticks.size(); ++i)
                    {
                        if (i < 4)
                        {
                            good = Near(ticks[i], mid * 10 / 11);
                        }
                        else if (i < 8)
                        {
                            good = ticks[i] == mid;
                        }
                        else
                        {
                            good = Near(ticks[i], mid * 12 / 11);
                        }
                    }
                    return good;
                };
                uint64 const spread = sum > 12 * middle ? sum - 12 * middle : 12 * middle - sum;
                uint64 const ratio = shaped && run[0] ? (uint64(run[kTicks - 1]) * 100 + run[0] / 2) / run[0] : 0;
                bool const ok = ran && shaped && ramped(run, middle) && ramped(glyph, glyphMiddle) && spread <= 8 &&
                                ratio >= 119 && ratio <= 121 && maxFirst == 24000 && maxSecond == 28000;

                std::string const value = std::string("agony=ticks=") + U(uint32(run.size())) + "/" + U(uint32(glyph.size())) +
                                          ",first=" + (run.empty() ? std::string("none") : U(run.front())) + ",middle=" +
                                          (middle ? U(middle) : std::string("none")) + ",last=" +
                                          (run.empty() ? std::string("none") : U(run.back())) + ",sum=" + U(sum) + "/" + U(12 * middle) +
                                          ",ratio=" + U(ratio) + ",glyph=" +
                                          (glyph.size() == kGlyphTicks ? U(glyph[12]) + "+" + U(glyph[13]) : std::string("none")) + "/" +
                                          (glyphMiddle ? U(glyphMiddle) : std::string("none")) + ",whole=" + std::to_string(maxFirst) + "/" +
                                          std::to_string(maxSecond);
                std::string const detail =
                    "Bane of Agony (" + U(kBaneOfAgony) + ") ticks twelve times, fourteen with the glyph (whole durations 24000 and 28000): ticks 1 to 4 "
                    "10/11 of the middle tick, 5 to 8 the middle tick, 9 on 12/11 of it, each within a point, the twelve ticks adding up to twelve "
                    "middle ticks within 8 points and the last over the first 1.2 (ratio 120); the 3.3.5 ramp halves the first four and grows "
                    "the next four by half (ratio 300)";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kBaneOfAgony = 980;
            static constexpr uint32 kGlyph = 56241;             ///< Glyph of Bane of Agony: +4 s
            static constexpr int32 kSpellPower = 3000;
            static constexpr uint32 kRunMs = 26000;
            static constexpr uint32 kGlyphRunMs = 30000;
            static constexpr uint32 kEndMs = 1000;
            static constexpr size_t kSteps = 3;
            static constexpr uint32 kRun = 0;
            static constexpr uint32 kGlyphRun = 1;
            static constexpr size_t kTicks = 12;                ///< 24 s every 2 s
            static constexpr size_t kGlyphTicks = 14;           ///< 28 s every 2 s
            static constexpr size_t kMiddleTick = 4;            ///< tick 5, by index
        };
        /**
         * S1424 `warlock-doom-and-gloom`: Doom and Gloom (18827 rank 1, 18829 rank 2: ADD_FLAT_MODIFIER of 4 and 8 on the critical
         * strike chance, misc 7, class mask [1024, 2, 0], which names Bane of Agony (980, mask [1024, 0, 0]) and Bane of Doom
         * (603, mask [0, 2, 0]); `spell_info.py 18827 18829 980 603`), put on a level 85 human warlock by call with him as the
         * aura's caster (lesson 22; not taught), the percentage points his spell modifiers add to the critical strike chance
         * of Bane of Agony and of Bane of Doom read through SpellModMgr::ApplySpellMod, the call the engine's own crit step
         * makes. No cast (the issue's claim is "Bane of Agony ticks crit, 15 of 81"). Steps, each a wait whose act is named:
         *  1. at 0.3 s: the modifiers read with no talent;
         *  2. at 0.8 s: rank 1 put on him, the modifiers read;
         *  3. at 1.3 s: rank 1 taken off, rank 2 put on him, the modifiers read.
         *
         * `doomgloom`: `doomgloom=none=<Agony>/<Doom>,rank1=<Agony>/<Doom>,rank2=<Agony>/<Doom>`, each the points of crit chance
         * added (percentage points, whole numbers). OK at `none=0/0,rank1=4/4,rank2=8/8`: the data's 4 and 8 on both banes. The
         * master reads the same modifier rows: the line is the same on both trees.
         */
        class WarlockDoomAndGloom : public WarlockSpecProofScenario
        {
        public:
            WarlockDoomAndGloom() : WarlockSpecProofScenario("warlock-doom-and-gloom", 1424, "doomgloom") {}

        protected:
            std::vector<Step> Steps() const override
            {
                return { Wait(kWaitMs), Wait(kWaitMs), Wait(kWaitMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return StagePrints({
                    // 18827: 26 fields, fnv 13bba1d2
                    { 18827, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 4 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7 }, { "eff0.EffectSpellClassMask.Flags", 8589935616 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 18829: 26 fields, fnv af9ffd16
                    { 18829, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 8 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7 }, { "eff0.EffectSpellClassMask.Flags", 8589935616 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (atRead)
                {
                    reads["read"] = 1;
                    return;
                }
                reads["ran"] = 1;
                if (k == 1)
                {
                    PutAura(p, kRank1, p);
                }
                else if (k == 2)
                {
                    p->Auras().RemoveAurasDueToSpell(kRank1);
                    PutAura(p, kRank2, p);
                }
                reads["agony"] = ModifiedBy(p, kAgony, SPELLMOD_CRITICAL_CHANCE, 0.0f);
                reads["doom"] = ModifiedBy(p, kDoom, SPELLMOD_CRITICAL_CHANCE, 0.0f);
                m_rec.Note("the crit chance his modifiers add to Bane of Agony " + std::to_string(reads["agony"]) + " and to Bane of Doom " + std::to_string(reads["doom"]) +
                           " (rank 1 held " + std::to_string(Holds(p, kRank1)) + ", rank 2 held " + std::to_string(Holds(p, kRank2)) + ")");
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                auto pair = [&st](uint32 k) { return std::to_string(Kept(st, k, "agony")) + "/" + std::to_string(Kept(st, k, "doom")); };
                bool const ok = pair(0) == "0/0" && pair(1) == "4/4" && pair(2) == "8/8";
                std::string const value = "doomgloom=none=" + pair(0) + ",rank1=" + pair(1) + ",rank2=" + pair(2);
                std::string const detail =
                    "Doom and Gloom (" + U(kRank1) + ", " + U(kRank2) + ") adds 4 and 8 points of critical strike chance to Bane of Agony (" + U(kAgony) + ") and Bane of Doom (" + U(kDoom) + ")";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kRank1 = 18827;
            static constexpr uint32 kRank2 = 18829;
            static constexpr uint32 kAgony = 980;
            static constexpr uint32 kDoom = 603;
            static constexpr uint32 kWaitMs = 500;
            static constexpr size_t kSteps = 3;
        };
    }

    void RegisterWarlockBaneOfAgonyScenarios(Runner& r)
    {
        r.Register(new WarlockBaneOfAgony());
        r.Register(new WarlockDoomAndGloom());
    }
}
