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

#include "StagedWarlockScenario.h"

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosWarlockDots.cpp
 * @brief The warlock's damage-over-time scenarios, orders 1311 to 1313: Bane of Agony's ramp, Drain Life's heal and
 * Drain Soul's execute, and Fel Flame's lengthening and Incinerate's bonus on an Immolated target.
 */

namespace Harness
{
    namespace
    {
        /**
         * What the three scenarios share: a level 85 human warlock, Precision (13843, put on him by call, so that no hit
         * can miss) and his spell crit taken to none by Increased Critical Spell (23434, at -100, by call), the reads of
         * the combat logs a step's windows hold, and steps that are waits whose acts are in ReadOwn, so that a step may
         * last as long as its channel or its ticks need.
         */
        class WarlockDotsScenario : public StagedWarlockScenario
        {
        public:
            WarlockDotsScenario(char const* name, int order, char const* ownCategory)
                : StagedWarlockScenario(name, order, ownCategory) {}

        protected:
            static constexpr uint32 kPrecision = 13843;         ///< +6% spell hit, put on him by call so that a hit cannot miss

            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return std::vector<std::pair<uint32, uint32> >();
            }

            void AfterStage(Player& p) override
            {
                PutAura(&p, kPrecision);
                int32 points = -kCritAuraPoints;
                p.CastCustomSpell(&p, kCritAura, &points, NULL, NULL, true);
                m_rec.Note("Precision (" + U(kPrecision) + ") put on him by call; his spell crit taken to none by " + U(kCritAura) +
                           " at -100: " + (p.HasAura(kCritAura) ? "held" : "not held"));
            }

            /// What ReadOwn kept of step k under `name`; -2 when the step was not read.
            static int64 Kept(St const& st, uint32 k, char const* name)
            {
                if (k >= st.seen.size())
                {
                    return -2;
                }
                std::map<std::string, int64>::const_iterator i = st.seen[k].reads.find(name);
                return i == st.seen[k].reads.end() ? -2 : i->second;
            }

            /// 1 when `unit` holds `spell`, else 0.
            static int64 Holds(Unit const* unit, uint32 spell)
            {
                return unit && unit->HasAura(spell) ? 1 : 0;
            }

            /// `amounts` joined by `+`; `none` for no amount.
            static std::string Joined(std::vector<uint32> const& amounts)
            {
                std::string out;
                for (size_t i = 0; i < amounts.size(); ++i)
                {
                    out += (i ? "+" : "") + U(amounts[i]);
                }
                return out.empty() ? std::string("none") : out;
            }

            /// Whether `got` is within a point of `want`: the fraction of a tick is cut off along the way.
            static bool Near(uint64 got, uint64 want)
            {
                return got + 1 >= want && got <= want + 1;
            }

            /// The amounts of the heals of `spell` about him in step k's windows, in order.
            std::vector<uint32> HealAmounts(uint32 k, uint32 spell) const
            {
                std::vector<uint32> amounts;
                std::vector<std::string> const windows = StepWindows(k);
                std::vector<Recorder::Seen> const& packets = m_rec.Packets();
                for (size_t i = 0; i < packets.size(); ++i)
                {
                    Trace::SpellHealLog log;
                    if (packets[i].opcode == SMSG_SPELLHEALLOG && !packets[i].payload.empty() &&
                        std::find(windows.begin(), windows.end(), packets[i].window) != windows.end() &&
                        Trace::ReadSpellHealLog(&packets[i].payload[0], packets[i].payload.size(), log) &&
                        log.spell == spell && log.target == m_rec.Roles().self)
                    {
                        amounts.push_back(log.heal);
                    }
                }
                return amounts;
            }
        };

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
         * S1312 `warlock-drains`: Drain Life (689) and Drain Soul (1120) at the Camel ten yards ahead, by a level 85 human
         * warlock with no talents, spell power 1000, three Soul Shards and no crit (23434 at -100). His health is set to
         * half by call before each Drain Life, so that no heal is cut by his full health; his mana is set to its maximum
         * before each cast. A channel is cast at the next update, so each step is long enough for its ticks, and a step
         * starts 300 ms after a multiple of 2 s, which no regeneration pulse of a Camel falls on. Steps, each a wait whose
         * act is named:
         *  1. at 0.3 s: his health to half, then Drain Life at the Camel, a channel of 3 s with a tick every second; the
         *     step lasts 4 s;
         *  2. at 4.3 s: Soulburn (74434) at himself; the step lasts 2 s;
         *  3. at 6.3 s: his health to half, then Drain Life as his client casts it (689), which the cast handler swaps for
         *     Drain Life under Soulburn (89420: 1.5 s, a tick every half second); the step lasts 2 s;
         *  4. at 8.3 s: Soulburn taken off by call if he holds it, the Camel's health to its maximum, then Drain Soul at
         *     the Camel, a channel of 15 s with a tick every 3 s; the step lasts 16 s;
         *  5. at 24.3 s: the Camel's health to 20% of its maximum, then Drain Soul again; the step lasts 16 s;
         *  6. at 40.3 s: the Camel's health to 30% of its maximum, then Drain Soul; the step lasts 8 s, which holds its
         *     ticks 1 and 2 (about 43.4 and 46.4 s);
         *  7. at 48.3 s: the Camel's health to 20%, between ticks 2 and 3, nothing cast; the step lasts 10 s, which holds
         *     the channel's ticks 3 to 5 (about 49.4, 52.4 and 55.4 s);
         *  8. at 58.3 s: nothing done; the step marks the end.
         * Each heal is the SMSG_SPELLHEALLOG of 89653 about him in its step's windows; each tick is the periodic log of its
         * spell. Drain Soul's execute is read at each tick: the channel begun at 30% deals its plain tick until the Camel
         * falls to 20%, then double.
         *
         * `drains`: `drains=life=<ticks of 689 in step 1>/<the heals joined by +>,soulburn=<ticks of 89420 in step 3>/<the
         * heals joined by +>,soul=<a tick at full health>/<a tick at 20%>/<the second over the first, in hundredths>,
         * cross=<ticks at 30%>:<the first>/<ticks after the fall>:<the first>`.
         * OK when each tick of Drain Life and of its Soulburn twin comes with one heal of 2% of his maximum health, the
         * fraction cut off (89653's effect, 2: "restoring $89653s1% of the caster's total health"), every tick of Drain
         * Soul at 20% is double every tick at full health within a point (the text: "at or below 25% health ... double the
         * normal damage"; the ratio is 200), and in the channel begun at 30% two ticks are plain and the three after the
         * Camel's fall to 20% are double within a point. The master heals nothing, deals four times the damage at 20%
         * (ratio 400) and decides that at the channel's apply, so the channel begun at 30% stays plain throughout: BUG.
         */
        class WarlockDrains : public WarlockDotsScenario
        {
        public:
            WarlockDrains() : WarlockDotsScenario("warlock-drains", 1312, "drains") {}

        protected:
            std::vector<uint32> Spells() const override { return { kDrainLife, kDrainSoul, kSoulburn }; }
            int32 SpellPower() const override { return kSpellPower; }
            bool Heals() const override { return true; }

            void AfterStage(Player& p) override
            {
                WarlockDotsScenario::AfterStage(p);
                StageShards(p, kShards);
                m_rec.Note("his shards " + U(Shards(p)) + " of " + U(p.GetMaxPower(POWER_SOUL_SHARDS)) + " set by call");
            }

            std::vector<Step> Steps() const override
            {
                return { Wait(kLifeMs), Wait(kSoulburnMs), Wait(kBurnMs), Wait(kFullMs), Wait(kLowMs), Wait(kCrossMs), Wait(kFallMs),
                         Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return {
                    // 689: 49 fields, fnv 77210027
                    { 689, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAmplitude", 1065353216 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 1000 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1040455827 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 5 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 89420: 49 fields, fnv f4519041
                    { 89420, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAmplitude", 1065353216 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 500 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1040455827 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 5 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 89653: 26 fields, fnv d429812f
                    { 89653, { { "eff0.present", 1 }, { "eff0.Effect", 136 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 8796093022208 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 74434: 49 fields, fnv c32df9e6
                    { 74434, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 10 }, { "eff0.EffectSpellClassMask.Flags", 550292684800 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 332 }, { "eff1.EffectBasePoints", 89420 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 10 }, { "eff1.EffectSpellClassMask.Flags", 8 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 93312: 26 fields, fnv 4d8bc7ed
                    { 93312, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 8589935616 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 1120: 49 fields, fnv 5d0fcd98
                    { 1120, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1052870967 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 1 }, { "eff2.EffectBasePoints", 25 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectIndex", 2 } } },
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
                if (k == kLife || k == kBurn)
                {
                    p->SetHealth(p->GetMaxHealth() / 2);
                    reads["maxHealth"] = p->GetMaxHealth();
                    reads["soulburn"] = Holds(p, kSoulburn);
                    reads["cast"] = k == kLife ? int64(CastAsHandler(p, kDrainLife, camel, uint8(k + 1)))
                                               : int64(CastAsClient(p, kDrainLife, camel, uint8(k + 1)));
                    m_rec.Note("his health " + U(p->GetHealth()) + " of " + U(p->GetMaxHealth()) + " set to half by call; he casts Drain Life with Soulburn " +
                               (reads["soulburn"] ? "held" : "not held") + (k == kLife ? " through the cast handler" : " as his client does") +
                               ": cast " + U(uint32(reads["cast"])));
                }
                else if (k == kSoulburnStep)
                {
                    reads["cast"] = int64(CastAsHandler(p, kSoulburn, p, uint8(k + 1)));
                    reads["held"] = Holds(p, kSoulburn);
                    m_rec.Note("he casts Soulburn: cast " + U(uint32(reads["cast"])) + ", his 74434 " + HolderOf(p, kSoulburn) +
                               ", his shards " + U(Shards(*p)));
                }
                else if (k == kFull || k == kLow || k == kCross)
                {
                    if (k == kFull)
                    {
                        reads["soulburn"] = Holds(p, kSoulburn);
                        p->RemoveAurasDueToSpell(kSoulburn);
                        m_rec.Note(std::string("his Soulburn ") + (reads["soulburn"] ? "was still on him; taken off by call" : "is gone"));
                    }
                    camel->SetHealth(k == kFull ? camel->GetMaxHealth() : camel->GetMaxHealth() * (k == kLow ? kLowPercent : kCrossPercent) / 100);
                    reads["camelHealth"] = camel->GetHealth();
                    reads["camelMax"] = camel->GetMaxHealth();
                    reads["cast"] = int64(CastAsHandler(p, kDrainSoul, camel, uint8(k + 1)));
                    m_rec.Note("the Camel's health " + U(camel->GetHealth()) + " of " + U(camel->GetMaxHealth()) + " set by call; he casts Drain Soul: cast " +
                               U(uint32(reads["cast"])));
                }
                else if (k == kFall)
                {
                    camel->SetHealth(camel->GetMaxHealth() * kLowPercent / 100);
                    reads["camelHealth"] = camel->GetHealth();
                    reads["camelMax"] = camel->GetMaxHealth();
                    reads["held"] = Holds(camel, kDrainSoul);
                    m_rec.Note("the Camel's health " + U(camel->GetHealth()) + " of " + U(camel->GetMaxHealth()) + " set by call, between two ticks of the "
                               "channel begun at 30%, which the Camel " + (reads["held"] ? "still holds" : "no longer holds"));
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
                ran = ran && Kept(st, kLife, "cast") == int64(kDrainLife) && Kept(st, kBurn, "cast") == int64(kDrainLife) &&
                      Kept(st, kSoulburnStep, "held") == 1 && Kept(st, kBurn, "soulburn") == 1 && Kept(st, kLife, "soulburn") == 0 &&
                      Kept(st, kFull, "cast") == int64(kDrainSoul) && Kept(st, kLow, "cast") == int64(kDrainSoul) &&
                      Kept(st, kCross, "cast") == int64(kDrainSoul);

                // Drain Life, and Drain Life under Soulburn: a heal of 2% of his maximum health with each tick.
                std::vector<uint32> const lifeTicks = TickAmounts(kLife, kDrainLife);
                std::vector<uint32> const lifeHeals = HealAmounts(kLife, kHeal);
                std::vector<uint32> const burnTicks = TickAmounts(kBurn, kBurnLife);
                std::vector<uint32> const burnHeals = HealAmounts(kBurn, kHeal);
                int64 const maxHealth = Kept(st, kLife, "maxHealth");
                uint32 const percent = uint32(DataPercent());
                uint32 const wanted = maxHealth > 0 ? uint32(maxHealth) * percent / 100 : 0;
                auto healed = [wanted](std::vector<uint32> const& ticks, std::vector<uint32> const& heals)
                {
                    bool good = ticks.size() >= 2 && heals.size() == ticks.size() && wanted > 0;
                    for (size_t i = 0; good && i < heals.size(); ++i)
                    {
                        good = heals[i] == wanted;
                    }
                    return good;
                };

                // Drain Soul: the ticks at full health, and at 20%.
                std::vector<uint32> const full = TickAmounts(kFull, kDrainSoul);
                std::vector<uint32> const low = TickAmounts(kLow, kDrainSoul);
                bool souls = full.size() >= 2 && low.size() >= 2 && full.front() > 0;
                for (size_t i = 0; souls && i < full.size(); ++i)
                {
                    souls = full[i] == full.front();
                }
                for (size_t i = 0; souls && i < low.size(); ++i)
                {
                    souls = Near(low[i], 2 * uint64(full.front()));
                }
                uint64 const ratio = !full.empty() && !low.empty() && full.front()
                                         ? (uint64(low.front()) * 100 + full.front() / 2) / full.front() : 0;

                // Drain Soul begun at 30%: its first two ticks are plain, and once the Camel has fallen to 20% the three after
                // are double, as the execute is read at each tick.
                std::vector<uint32> const before = TickAmounts(kCross, kDrainSoul);
                std::vector<uint32> const after = TickAmounts(kFall, kDrainSoul);
                bool crossed = before.size() == 2 && after.size() == 3 && Kept(st, kFall, "held") == 1 && !full.empty() && full.front() > 0;
                for (size_t i = 0; crossed && i < before.size(); ++i)
                {
                    crossed = before[i] == full.front();
                }
                for (size_t i = 0; crossed && i < after.size(); ++i)
                {
                    crossed = Near(after[i], 2 * uint64(full.front()));
                }

                bool const ok = ran && healed(lifeTicks, lifeHeals) && healed(burnTicks, burnHeals) && souls && crossed;
                std::string const value = "drains=life=" + U(uint32(lifeTicks.size())) + "/" + Joined(lifeHeals) + ",soulburn=" +
                                          U(uint32(burnTicks.size())) + "/" + Joined(burnHeals) + ",soul=" +
                                          (full.empty() ? std::string("none") : U(full.front())) + "/" +
                                          (low.empty() ? std::string("none") : U(low.front())) + "/" + U(ratio) + ",cross=" + U(uint32(before.size())) + ":" +
                                          (before.empty() ? std::string("none") : U(before.front())) + "/" + U(uint32(after.size())) + ":" +
                                          (after.empty() ? std::string("none") : U(after.front()));
                std::string const detail =
                    "each tick of Drain Life (" + U(kDrainLife) + ") and of its Soulburn twin (" + U(kBurnLife) + ") heals him through " + U(kHeal) +
                    " for " + U(percent) + "% of his maximum health (" + U(wanted) + ", the fraction cut off), and Drain Soul (" + U(kDrainSoul) +
                    ") at 20% of the Camel's health deals double each tick of Drain Soul at full health (ratio 200), and a channel begun at 30% deals "
                    "its plain tick until the Camel falls to 20% and double after, the execute being read at each tick; the 3.3.5 code heals nothing, "
                    "deals four times (ratio 400) and decides it once, at the channel's apply";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kDrainLife = 689;
            static constexpr uint32 kBurnLife = 89420;          ///< Drain Life under Soulburn
            static constexpr uint32 kHeal = 89653;              ///< the heal of each tick: 2% of his maximum health
            static constexpr uint32 kDrainSoul = 1120;
            static constexpr uint32 kSoulburn = 74434;
            static constexpr int32 kSpellPower = 1000;
            static constexpr uint32 kShards = 3;
            static constexpr uint32 kLowPercent = 20;           ///< under the 25% of Drain Soul's third effect
            static constexpr uint32 kCrossPercent = 30;         ///< over it: the channel begun here is plain until the Camel falls
            static constexpr uint32 kLifeMs = 4000;
            static constexpr uint32 kSoulburnMs = 2000;
            static constexpr uint32 kBurnMs = 2000;
            static constexpr uint32 kFullMs = 16000;
            static constexpr uint32 kLowMs = 16000;
            static constexpr uint32 kCrossMs = 8000;            ///< holds the ticks 1 and 2 of the channel begun at 30%
            static constexpr uint32 kFallMs = 10000;            ///< holds its ticks 3 to 5
            static constexpr uint32 kEndMs = 2000;
            static constexpr size_t kSteps = 8;
            static constexpr uint32 kLife = 0;
            static constexpr uint32 kSoulburnStep = 1;
            static constexpr uint32 kBurn = 2;
            static constexpr uint32 kFull = 3;
            static constexpr uint32 kLow = 4;
            static constexpr uint32 kCross = 5;
            static constexpr uint32 kFall = 6;

            /// The percent of his maximum health the heal's effect holds in the client's data.
            static int32 DataPercent()
            {
                SpellEntry const* info = sSpellStore.LookupEntry(kHeal);
                return info ? info->CalculateSimpleValue(EFFECT_INDEX_0) : 0;
            }
        };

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
         * cast (the scaling row's variance: Unit::CalculateSpellDamage, which `BaseBand` reckons the band of), and the hit
         * is that roll plus the spell-power part of the damage formula, which is read at the act of the cast
         * (Unit::SpellDamageBonusDone of 0 damage: the coefficient's share times the done multiplier, 1 here, no fire
         * modifier being staged) and taken off the hit. So each hit is judged in its own band and the two hits are not
         * compared with each other: one pair cannot tell a sixth from a quarter on every roll, which the unit test of
         * the row does.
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
                    reads["part"] = info ? int64(p->SpellDamageBonusDone(camel, info, 0, SPELL_DIRECT_DAMAGE)) : -1;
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

            /// The band Incinerate's base rolls in at `level`, as Unit::CalculateSpellDamage reckons it: the scaling row's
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

    void RegisterWarlockDotsScenarios(Runner& r)
    {
        r.Register(new WarlockBaneOfAgony());
        r.Register(new WarlockDrains());
        r.Register(new WarlockFelFlameIncinerate());
    }
}
