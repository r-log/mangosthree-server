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

#include "Harness/scenarios/shaman/ShamanScenarioHelpers.h"
#include "Opcodes.h"
#include "data/world/ObjectMgr.h"

#include <algorithm>
#include <cstdlib>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosShamanSearingFlames.cpp
 * @brief Searing Flames (1706): Searing Totem's bolt sets the target aflame, a DoT of the bolt's fifth a stack.
 */

namespace Harness
{
    using namespace ShamanScenarios;

    namespace
    {
        /// The fingerprints of Searing Totem's summon (3599) and bolt (3606), Searing Flames ranks 1 and 3 (77655, 77657) and its
        /// DoT (77661), and Hit Me (100446), as prints.py writes them from the client data; the stage's holders come with the
        /// stage.
        std::vector<SpellPrint> const& FlamesPrints()
        {
            static std::vector<SpellPrint> const prints =
            {
                // 3599: 26 fields, fnv 16f6ada6
                { 3599, { { "eff0.present", 1 }, { "eff0.Effect", 28 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2523 }, { "eff0.EffectMiscValue_1", 63 }, { "eff0.ImplicitTarget_0", 44 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 3606: 26 fields, fnv 12de2463
                { 3606, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 8 }, { "eff0.EffectBonusCoefficient", 1043005964 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 3 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 77655: 26 fields, fnv f66ce97f
                { 77655, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 33 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 77657: 26 fields, fnv c34c7034
                { 77657, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 77661: 26 fields, fnv 1b8a170a
                { 77661, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBonusCoefficient", 1023987312 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 100446: 72 fields, fnv d831e1e8
                { 100446, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 49 }, { "eff0.EffectBasePoints", -10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 184 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 186 }, { "eff2.EffectBasePoints", 20 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 127 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
            };
            return prints;
        }

        /**
         * S1706 `shaman-searing-flames`: the Enhancement stage (a level 85 dwarf shaman at 3000 spell power, the crit aura at
         * -100), Searing Flames rank 3 (77657: 100 percent) put on him by call as the aura's caster, a mastery rating of 0,
         * Searing Totem dropped (his triggered cast of 3599), and a Camel 10 yards ahead with Hit Me (100446), which he
         * attacks (a point of melee damage: he and the totem are then in combat, and the totem bolts it). Steps of 1.0 s (a
         * bolt comes at most every 1.5 s, so a step holds at most one), each read at its act, before anything the act does:
         * the Camel's holder of his 77661 (stacks, time left, whole duration); the Camel's health is set to its maximum.
         *  1. the staging;
         *  2-24. rank 3: the bolts and the ticks;
         *  25. the DoT taken off the Camel, rank 3 taken off him and rank 1 (77655: 33 percent) put on him, the totem ended
         *      and dropped again (its time runs out at 60 s);
         *  26-65. rank 1: at each act the DoT is read, then taken off the Camel, so that the next act reads whether a bolt of
         *      the step set it aflame (the bolt and its application are one instant);
         *  66. the last read; the totem ended.
         *
         * `flames`: `r3=<applied>/<landed>,ticks=<ok|bad|none>,r1=<applied>/<landed>`. `landed` is the Searing Bolts (3606)
         * whose damage log the step's windows hold; `applied` for rank 3 is the steps whose act finds the holder refreshed (its
         * maximum duration changed, or its time left above what the step before it left less the step's length, 0.7 s
         * over) or newly there, and for rank 1 the
         * steps whose act finds the holder there. OK at `r3` equal at five or more with the stacks reaching 5 and never above,
         * the holder's whole duration 15 s (the DoT's data) and at a renewal the rest of the running tick, every
         * non-crit tick (the amount with what was absorbed and resisted) equal to the stacks x a fifth of the latest
         * bolt before it within 1 a stack (a tick whose step holds a bolt may belong to the bolt before it or the one
         * in it, and to the stacks at the step's start or its end: either is accepted), at least three of them, 3 s
         * apart (2 to 4 steps), and rank 1 at 1 application or more of at most `landed` (33 percent a bolt; none in 24
         * bolts has a chance of 0.006 percent). The master has no Searing Flames: BUG at
         * `r3=0/<n>,ticks=none,r1=0/<m>`.
         */
        class ShamanSearingFlames : public EnhancementProofScenario
        {
        public:
            ShamanSearingFlames() : EnhancementProofScenario("shaman-searing-flames", 1706, "flames") {}

        protected:
            /// Hit Me on the Camel, so that no bolt misses.
            uint32 TargetAura() const override { return kHitMe; }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    steps.push_back(Wait(kStepMs));
                }
                return steps;
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = EnhancementPrintsFor({});
                prints.insert(prints.end(), FlamesPrints().begin(), FlamesPrints().end());
                return prints;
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
                    return;
                }
                reads["ran"] = 1;
                SpellAuraHolder* dot = camel->Auras().GetSpellAuraHolder(kSearingFlamesDot, p->GetObjectGuid());
                reads["has"] = dot ? 1 : 0;
                reads["stacks"] = dot ? int64(dot->GetStackAmount()) : 0;
                reads["left"] = dot ? int64(dot->GetAuraDuration()) : 0;
                reads["whole"] = dot ? int64(dot->GetAuraMaxDuration()) : 0;
                camel->SetHealth(camel->GetMaxHealth());
                if (k == kStageStep)
                {
                    PutAura(p, kRankThree, p);
                    reads["talent"] = Holds(p, kRankThree);
                    AttackCamel(*p, *camel);
                    reads["combat"] = p->IsInCombat() ? 1 : 0;
                    DropTotem(*p, kSearingTotemSpell);
                    Totem* totem = FirstTotem(*p);
                    reads["totem"] = totem && totem->GetEntry() == kSearingTotem ? 1 : 0;
                    m_rec.Note(std::string("he holds ") + U(kRankThree) + ": " + (reads["talent"] ? "yes" : "no") + "; he is " +
                               (reads["combat"] ? "in" : "not in") + " combat; " + TotemText(ReadTotem(totem)));
                    return;
                }
                m_rec.Note("the Camel's holder of his " + U(kSearingFlamesDot) + ": " + (dot ? "held" : "none") + ", " + std::to_string(reads["stacks"]) +
                           " stacks, " + std::to_string(reads["left"]) + " ms left of " + std::to_string(reads["whole"]));
                if (k == kSwapStep)
                {
                    camel->Auras().RemoveAurasDueToSpell(kSearingFlamesDot);
                    p->Auras().RemoveAurasDueToSpell(kRankThree);
                    PutAura(p, kRankOne, p);
                    reads["rankOne"] = Holds(p, kRankOne);
                    reads["rankThreeGone"] = Holds(p, kRankThree) ? 0 : 1;
                    EndTotems(p);
                    DropTotem(*p, kSearingTotemSpell);
                    Totem* totem = FirstTotem(*p);
                    reads["totem"] = totem && totem->GetEntry() == kSearingTotem ? 1 : 0;
                    m_rec.Note(std::string("rank 3 off him, rank 1 (") + U(kRankOne) + ") on him: " + (reads["rankOne"] ? "held" : "not held") + "; the totem dropped again");
                    return;
                }
                if (k > kSwapStep && k < kSteps - 1)
                {
                    camel->Auras().RemoveAurasDueToSpell(kSearingFlamesDot);
                }
                if (k == kSteps - 1)
                {
                    EndTotems(p);
                    camel->Auras().RemoveAurasDueToSpell(kSearingFlamesDot);
                }
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                bool const staged = Kept(st, kStageStep, "talent") == 1 && Kept(st, kStageStep, "combat") == 1 && Kept(st, kStageStep, "totem") == 1 &&
                                    Kept(st, kSwapStep, "rankOne") == 1 && Kept(st, kSwapStep, "rankThreeGone") == 1 && Kept(st, kSwapStep, "totem") == 1;

                std::vector<std::vector<Bolt> > bolts;
                std::vector<std::vector<Tick> > ticks;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    bolts.push_back(BoltsOf(st, k));
                    ticks.push_back(TicksOf(st, k));
                }

                // Rank 3: the applications between the acts k-1 and k, against the bolts that landed in step k-1.
                uint32 landed3 = 0;
                uint32 applied3 = 0;
                int64 maxStacks = 0;
                int64 maxWhole = 0;
                for (uint32 k = 0; k < kSwapStep; ++k)
                {
                    landed3 += uint32(bolts[k].size());
                }
                for (uint32 k = 1; k <= kSwapStep; ++k)
                {
                    bool const has = Kept(st, k, "has") == 1;
                    bool const hadBefore = Kept(st, k - 1, "has") == 1;
                    // a renewal ends the holder 15 s after its next tick: a new maximum duration, or time gained
                    bool const refreshed = has && (!hadBefore || Kept(st, k, "whole") != Kept(st, k - 1, "whole") ||
                        Kept(st, k, "left") - (Kept(st, k - 1, "left") - int64(kStepMs)) > kRefreshMs);
                    applied3 += refreshed ? 1 : 0;
                    maxStacks = std::max(maxStacks, Kept(st, k, "stacks"));
                    maxWhole = std::max(maxWhole, Kept(st, k, "whole"));
                }

                // The ticks of the steps of rank 3, each against the bolts and the stacks around its step.
                uint32 okTicks = 0, badTicks = 0, critTicks = 0;
                std::vector<uint32> tickSteps;
                std::string firstBad;
                for (uint32 k = 0; k < kSwapStep; ++k)
                {
                    for (size_t i = 0; i < ticks[k].size(); ++i)
                    {
                        tickSteps.push_back(k);
                        if (ticks[k][i].crit)
                        {
                            ++critTicks;
                            continue;
                        }
                        std::vector<int64> words;
                        for (uint32 j = k; j-- > 0;)
                        {
                            if (!bolts[j].empty())
                            {
                                words.push_back(int64(bolts[j].back().damage / 5));
                                break;
                            }
                        }
                        for (size_t b = 0; b < bolts[k].size(); ++b)
                        {
                            words.push_back(int64(bolts[k][b].damage / 5));
                        }
                        bool fits = false;
                        for (size_t w = 0; w < words.size() && !fits; ++w)
                        {
                            for (uint32 s = k; s <= k + 1 && !fits; ++s)
                            {
                                int64 const stacks = Kept(st, s, "stacks");
                                fits = stacks > 0 && std::llabs(int64(ticks[k][i].total) - words[w] * stacks) <= stacks;
                            }
                        }
                        if (fits)
                        {
                            ++okTicks;
                        }
                        else
                        {
                            ++badTicks;
                            firstBad = firstBad.empty() ? "step " + U(k + 1) + " tick " + U(ticks[k][i].total) : firstBad;
                        }
                    }
                }
                bool spaced = true;
                for (size_t i = 1; i < tickSteps.size(); ++i)
                {
                    uint32 const gap = tickSteps[i] - tickSteps[i - 1];
                    spaced = spaced && gap >= 2 && gap <= 4;
                }
                bool const ticksOk = okTicks >= 3 && badTicks == 0 && spaced;
                std::string const tickWord = okTicks + badTicks + critTicks == 0 ? "none" : ticksOk ? "ok" : "bad";

                // Rank 1: the steps whose act finds the holder there, against the bolts of the step before.
                uint32 landed1 = 0;
                uint32 applied1 = 0;
                for (uint32 k = kSwapStep + 1; k < kSteps; ++k)
                {
                    landed1 += uint32(bolts[k - 1].size());
                    applied1 += Kept(st, k, "has") == 1 ? 1 : 0;
                }

                bool const r3Ok = landed3 >= 5 && applied3 == landed3 && maxStacks == 5;
                bool const wholeOk = maxWhole >= 14000 && maxWhole < 18000;
                bool const r1Ok = applied1 >= 1 && applied1 <= landed1;
                std::string const value = "r3=" + U(applied3) + "/" + U(landed3) + ",ticks=" + tickWord + ",r1=" + U(applied1) + "/" + U(landed1);
                bool const ok = staged && r3Ok && wholeOk && ticksOk && r1Ok;
                std::string const detail =
                    "Searing Totem's bolt (" + U(kSearingBolt) + ") sets its target aflame (" + U(kSearingFlamesDot) + ") at the chance of his Searing Flames rank "
                    "(" + U(kRankThree) + ": 100 percent, " + U(kRankOne) + ": 33), and the shaman owns the DoT; it stacks to 5, lasts 15 s from the latest bolt "
                    "and ticks every 3 s for a fifth of the latest bolt's damage a stack; rank 3 applications " + U(applied3) + " of " + U(landed3) +
                    " bolts, the stacks reached " + std::to_string(maxStacks) + " (never above 5), the whole duration " + std::to_string(maxWhole) + " ms, ticks ok " +
                    U(okTicks) + ", bad " + U(badTicks) + ", crit " + U(critTicks) + (firstBad.empty() ? "" : " (" + firstBad + ")") + ", spaced " + (spaced ? "yes" : "no") +
                    "; the staging held: " + (staged ? "yes" : "no");
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// One Searing Bolt that landed: its damage with what was absorbed and resisted (what the bolt's word is a fifth of)
            /// and whether it crit.
            struct Bolt
            {
                uint32 damage = 0;
                bool crit = false;
            };

            /// One tick of the DoT: its damage with what was absorbed and resisted, and whether it crit.
            struct Tick
            {
                uint32 total = 0;
                bool crit = false;
            };

            /// The Searing Bolts that landed on the Camel in step k's windows, in order.
            std::vector<Bolt> BoltsOf(St const& st, uint32 k) const
            {
                std::vector<Bolt> bolts;
                std::vector<std::string> const windows = StepWindows(k);
                std::vector<Recorder::Seen> const& packets = m_rec.Packets();
                for (size_t i = 0; i < packets.size(); ++i)
                {
                    Trace::SpellDamageLog log;
                    if (packets[i].opcode != SMSG_SPELLNONMELEEDAMAGELOG || packets[i].payload.empty() ||
                        std::find(windows.begin(), windows.end(), packets[i].window) == windows.end() ||
                        !Trace::ReadSpellDamageLog(&packets[i].payload[0], packets[i].payload.size(), log) || log.spell != kSearingBolt ||
                        log.target != st.target.GetRawValue())
                    {
                        continue;
                    }
                    Bolt bolt;
                    bolt.damage = log.damage + log.absorb + log.resist;
                    bolt.crit = (log.hitInfo & 0x2) != 0;
                    bolts.push_back(bolt);
                }
                return bolts;
            }

            /// The ticks of the DoT of his that landed on the Camel in step k's windows, in order.
            std::vector<Tick> TicksOf(St const& st, uint32 k) const
            {
                std::vector<Tick> ticks;
                std::vector<std::string> const windows = StepWindows(k);
                std::vector<Recorder::Seen> const& packets = m_rec.Packets();
                for (size_t i = 0; i < packets.size(); ++i)
                {
                    Trace::PeriodicAuraLog log;
                    if (packets[i].opcode != SMSG_PERIODICAURALOG || packets[i].payload.empty() ||
                        std::find(windows.begin(), windows.end(), packets[i].window) == windows.end() ||
                        !Trace::ReadPeriodicAuraLog(&packets[i].payload[0], packets[i].payload.size(), log) || log.spell != kSearingFlamesDot ||
                        log.target != st.target.GetRawValue() || log.caster != st.player.GetRawValue())
                    {
                        continue;
                    }
                    for (Trace::PeriodicAuraLogEntry const& entry : log.entries)
                    {
                        if (entry.aura == 3)
                        {
                            Tick tick;
                            tick.total = entry.amount + entry.absorb + entry.resist;
                            tick.crit = entry.critical != 0;
                            ticks.push_back(tick);
                        }
                    }
                }
                return ticks;
            }

            /// He attacks the Camel: a point of melee damage dealt to it (UnitCombat::DealDamage starts his attack, puts him on its
            /// threat list and both in combat), as 1625's staging does.
            static void AttackCamel(Player& p, Creature& camel)
            {
                p.Combat().DealDamage(&camel, 1, NULL, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, NULL, false);
            }

            static constexpr uint32 kSearingTotemSpell = 3599;
            static constexpr uint32 kSearingBolt = 3606;
            static constexpr uint32 kRankOne = 77655;
            static constexpr uint32 kRankThree = 77657;
            static constexpr uint32 kSearingFlamesDot = 77661;
            static constexpr uint32 kHitMe = 100446;
            static constexpr uint32 kStepMs = 1000;
            static constexpr int64 kRefreshMs = 700;                   ///< a refresh leaves this much more time than the step before less its length
            static constexpr uint32 kStageStep = 0;
            static constexpr uint32 kSwapStep = 24;
            static constexpr uint32 kSteps = 66;
        };
    }

    void RegisterShamanSearingFlamesScenarios(Runner& r)
    {
        r.Register(new ShamanSearingFlames());
    }
}
