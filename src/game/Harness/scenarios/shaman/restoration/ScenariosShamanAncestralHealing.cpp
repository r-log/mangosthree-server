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
#include <cstdio>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosShamanAncestralHealing.cpp
 * @brief Ancestral Healing (1723): Ancestral Fortitude on the ally a critical heal lands on, and Ancestral Vigor, the
 * ally's maximum health raised by a share of any heal that is not a proc's.
 */

namespace Harness
{
    using namespace ShamanScenarios;

    namespace
    {
        /// The fingerprints of Ancestral Healing rank 2 (16235) with Fortitude (16236) and Vigor (105284), the heals the
        /// scenario casts (Healing Wave 331, Healing Surge 8004, Greater Healing Wave 77472, Riptide 61295, Unleash Life 73685,
        /// Healing Rain 73920 with its heal 73921) and Earth Shield (974) with its heal (379), as prints.py writes them from
        /// the client data.
        std::vector<SpellPrint> const& AncestralHealingPrints()
        {
            static std::vector<SpellPrint> const prints =
            {
                // 16235: 49 fields, fnv 14124244
                { 16235, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 16236 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 10 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 16236: 26 fields, fnv 2c3b5bdb
                { 16236, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 87 }, { "eff0.EffectBasePoints", -10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 105284: 26 fields, fnv 94198863
                { 105284, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 34 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 331: 26 fields, fnv aa4b5bdb
                { 331, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 33 }, { "eff0.EffectBonusCoefficient", 1050320830 }, { "eff0.EffectChainAmplitude", 1045220557 }, { "eff0.EffectDieSides", 11 }, { "eff0.EffectRealPointsPerLevel", 1060320051 }, { "eff0.ImplicitTarget_0", 45 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 8004: 26 fields, fnv a93c29ef
                { 8004, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 161 }, { "eff0.EffectBonusCoefficient", 1056394183 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 25 }, { "eff0.EffectRealPointsPerLevel", 1071225242 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 77472: 26 fields, fnv 15b43baa
                { 77472, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 33 }, { "eff0.EffectBonusCoefficient", 1064799568 }, { "eff0.EffectChainAmplitude", 1045220557 }, { "eff0.EffectDieSides", 11 }, { "eff0.EffectRealPointsPerLevel", 1060320051 }, { "eff0.ImplicitTarget_0", 45 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 61295: 72 fields, fnv 2851010d
                { 61295, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 638 }, { "eff0.EffectBonusCoefficient", 1047770694 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 53 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 8 }, { "eff1.EffectAuraPeriod", 3000 }, { "eff1.EffectBasePoints", 133 }, { "eff1.EffectBonusCoefficient", 1038509670 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 21 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.EffectBasePoints", 25 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectIndex", 2 } } },
                // 73685: 72 fields, fnv bd8e64e0
                { 73685, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 479 }, { "eff0.EffectBonusCoefficient", 1045287666 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 41 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 448 }, { "eff1.EffectSpellClassMask.Flags2", 65552 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 108 }, { "eff2.EffectBasePoints", 20 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 22 }, { "eff2.EffectSpellClassMask.Flags2", 16 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                // 73920: 49 fields, fnv 351054fa
                { 73920, { { "eff0.present", 1 }, { "eff0.Effect", 27 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 13 }, { "eff0.ImplicitTarget_0", 87 }, { "eff0.ImplicitTarget_1", 88 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 226 }, { "eff1.EffectAuraPeriod", 2000 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 73921: 26 fields, fnv 3ff05ca7
                { 73921, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 1826 }, { "eff0.EffectBonusCoefficient", 1033610723 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 347 }, { "eff0.EffectRadiusIndex_1", 13 }, { "eff0.ImplicitTarget_0", 87 }, { "eff0.ImplicitTarget_1", 31 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 974: 49 fields, fnv cc4e5d79
                { 974, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 150 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 149 }, { "eff1.EffectBasePoints", 30 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 126 }, { "eff1.EffectMiscValue_1", 15 }, { "eff1.ImplicitTarget_0", 21 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 379: 26 fields, fnv 9f4b84ba
                { 379, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            };
            return prints;
        }

        /**
         * S1723 `shaman-ancestral-healing`: the Restoration stage, Ancestral Healing rank 2 (16235) put on him by call with
         * himself as its caster, and his friend 15 yards away in his group at half health. His heals are triggered casts, each
         * in the act of a wait step, the friend's health halved and the cooldown taken off by call before each; the friend's
         * Fortitude (16236) and Vigor (105284) are taken off by call at the acts that say so. Steps:
         *  1. stage; 2. a Healing Wave, his crit made none (SetCrit); 3. a Greater Healing Wave, his crit certain, the Vigor of
         *  step 2 left standing; 4. a Healing Surge, crit certain, the Vigor left standing (a smaller heal adds its own share to it);
         *  5. Riptide, crit certain (the friend's auras taken off first), read before its first tick; 6. the friend's auras
         *  taken off and his crit made certain, Riptide's first tick landing in this step's wait (three seconds after the cast);
         *  7. a step that touches nothing and reads the tick's Fortitude and Vigor and the holder's amount, then takes the Riptide off;
         *  8. Unleash Life (its buff taken off him after the cast), crit certain; 9. Healing Rain at the friend's place, crit
         *  certain, read before its second tick, the rain taken off at the read; 10. the friend's auras taken off, Earth Shield
         *  on the friend and the Camel's swings at him: each swing is followed by the shield's heal 379.
         *
         * Each Vigor is judged against its heal's log and the friend's maximum health as the act read it: `min(the Vigor held
         * before the heal + min(the rank's percent of the heal, a tenth of the maximum), a tenth of the maximum)`, the percent read
         * from the rank's effect 1 (10), within a point (the retail 4.3.4 sniff, build 15595: 19 of 19 steps add 10.0% of the heal onto
         * the Vigor held); Riptide's tick against its periodic log as logged (crit included), within a point.
         *
         * `ancestralHealing`: `fortCrit=<n>/5,fortNonCrit=<n>,vigor=<n>/6,procVigor=<n>`. fortCrit counts the critical heals of
         * Greater Healing Wave, Riptide, Riptide's first tick (its periodic log says critical), Unleash Life and Healing Rain whose friend held Fortitude (a 15 s holder) after it;
         * fortNonCrit the heals that did not crit (Healing Wave) that gave it; vigor the six heals (Healing Wave, Greater
         * Healing Wave, Healing Surge, Riptide by its heal and its tick, Unleash Life, Healing Rain) whose Vigor was as judged;
         * procVigor the Vigor holders the friend held after Earth Shield's heals (at least one landed). OK at
         * `fortCrit=5/5,fortNonCrit=0,vigor=6/6,procVigor=0`. The master keeps the larger of the Vigor held and a heal's share instead of
         * adding them: BUG at `fortCrit=5/5,fortNonCrit=0,vigor=<fewer than 6>/6,procVigor=0`.
         */
        class ShamanAncestralHealing : public RestorationProofScenario
        {
        public:
            ShamanAncestralHealing() : RestorationProofScenario("shaman-ancestral-healing", 1723, "ancestralHealing") {}

        protected:
            std::vector<uint32> Spells() const override
            {
                return { kHealingWave, kHealingSurge, kGreaterHealingWave, kRiptide, kHealingRainSpell };
            }

            /// The friend, 15 yards from him in his group.
            void AfterStage(Player& p) override
            {
                RestorationProofScenario::AfterStage(p);
                m_staged = StageFriend(p, kAheadYards);
                m_rec.Note(std::string("the friend ") + (m_staged ? "spawned" : "not spawned") + ", 15 yards from him, in his group");
            }

            std::vector<Step> Steps() const override
            {
                static uint32 const ms[kSteps] = { 1500, 3000, 3000, 3000, 2000, 2500, 1500, 2500, 1500, 3500 };
                std::vector<Step> steps;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    steps.push_back(Wait(ms[k]));
                }
                return steps;
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = RestorationPrintsFor({});
                prints.insert(prints.end(), AncestralHealingPrints().begin(), AncestralHealingPrints().end());
                return prints;
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                Player* friendPlayer = Friend();
                if (atRead)
                {
                    reads["read"] = 1;
                    reads["fort"] = Holds(friendPlayer, kFortitude);
                    reads["fortMs"] = HolderLeft(friendPlayer, kFortitude);
                    reads["vigor"] = AmountOf(friendPlayer, kVigor, EFFECT_INDEX_0);
                    reads["vigors"] = VigorHolders(friendPlayer);
                    if (k == 0)
                    {
                        reads["rank"] = Holds(p, kRankTwo);
                        reads["percent"] = AmountOf(p, kRankTwo, EFFECT_INDEX_1);
                    }
                    else if (k == kTickReadStep)
                    {
                        // the step after the wait the tick landed in: its Fortitude and Vigor were read above
                        reads["tick"] = AmountOf(friendPlayer, kRiptide, EFFECT_INDEX_1);
                        friendPlayer->Auras().RemoveAurasDueToSpell(kRiptide);
                    }
                    else if (k == kRainStep)
                    {
                        p->Auras().RemoveAurasDueToSpell(kHealingRainSpell);
                    }
                    if (k == kSteps - 1)
                    {
                        LeaveTheGroup(p);
                    }
                    return;
                }
                reads["ran"] = 1;
                bool const here = m_staged && friendPlayer && camel && friendPlayer->GetGroup() == m_group.get();
                reads["staged"] = here ? 1 : 0;
                if (!here)
                {
                    m_rec.Note("the friend was not staged as wanted");
                    return;
                }
                if (k == 0)
                {
                    PutAura(p, kRankTwo, p);
                    m_rec.Note(std::string("Ancestral Healing rank 2 put on him by call: ") + (p->Auras().HasAura(kRankTwo) ? "held" : "not held"));
                    return;
                }
                if (k == kTickReadStep)
                {
                    // Riptide's first tick landed in the wait of the step before; this step only reads it, and touches nothing.
                    m_rec.Note("Riptide's first tick has landed: its Fortitude, its Vigor and the holder are read at this step's end");
                    return;
                }
                // The friend's auras are left standing only where a step judges the one before it.
                if (k != kGreaterStep && k != kSurgeStep)
                {
                    friendPlayer->Auras().RemoveAurasDueToSpell(kFortitude);
                    friendPlayer->Auras().RemoveAurasDueToSpell(kVigor);
                }
                reads["cur"] = std::max<int64>(0, AmountOf(friendPlayer, kVigor, EFFECT_INDEX_0));
                reads["maxHealth"] = friendPlayer->GetMaxHealth();
                p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                if (k == kTickStep)
                {
                    // Riptide's holder, cast at the step before, ticks at three seconds, inside this step's wait; the step only took
                    // the friend's auras off, and the step after it reads the tick.
                    SetCrit(*p, true);
                    m_rec.Note("the friend's Fortitude and Vigor taken off by call, his crit made certain again for Riptide's first tick, which is awaited");
                    return;
                }
                if (k == kShieldStep)
                {
                    ShieldStep(*p, *friendPlayer, camel, reads);
                    return;
                }
                HalveHealth(friendPlayer);
                SetCrit(*p, k != kWaveStep);
                if (k == kRainStep)
                {
                    p->Casting().RemoveSpellCooldown(kHealingRainSpell, true);
                    float const x = friendPlayer->Where().X();
                    float const y = friendPlayer->Where().Y();
                    float const z = friendPlayer->Where().Z();
                    m_rec.Note("Healing Rain cast at the friend's place, triggered, his crit certain");
                    p->CastSpell(x, y, z, kHealingRainSpell, true);
                    return;
                }
                uint32 const spell = SpellOf(k);
                p->Casting().RemoveSpellCooldown(spell, true);
                m_rec.Note(std::string("a heal of ") + U(spell) + " at the friend, triggered, his crit " + (k == kWaveStep ? "none" : "certain"));
                p->CastSpell(friendPlayer, spell, true);
                if (spell == kUnleashLifeSpell)
                {
                    p->Auras().RemoveAurasDueToSpell(kUnleashLifeSpell);
                    p->Casting().RemoveSpellCooldown(kUnleashLifeSpell, true);
                }
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kSteps) || Kept(st, 0, "staged") != 1 || Kept(st, 0, "rank") != 1 || Kept(st, 0, "percent") <= 0)
                {
                    return "BUG(staging: the steps did not all run, or the friend and Ancestral Healing were not staged as wanted)";
                }
                int64 const percent = Kept(st, 0, "percent");
                std::string detail;
                // Fortitude: the four critical heals, and the one that did not crit.
                uint32 fortCrit = 0;
                uint32 const critSteps[] = { kGreaterStep, kRiptideStep, kTickStep, kLifeStep, kRainStep };
                for (uint32 step : critSteps)
                {
                    // Riptide's tick is no heal log: its entry is the periodic log's (amount as logged, crit included)
                    FirstHealResult const heal = step == kTickStep ? FirstTick(kTickStep) : FirstHeal(step);
                    uint32 const at = step == kTickStep ? kTickReadStep : step;      // the step whose read holds the value
                    bool const held = heal.found && heal.crit && Kept(st, at, "fort") == 1 && Kept(st, at, "fortMs") > 10000 && Kept(st, at, "fortMs") <= 15000;
                    fortCrit += held ? 1 : 0;
                    detail += "Fortitude after " + U(SpellOf(step)) + (step == kTickStep ? " tick" : "") + " (crit " + (heal.crit ? "yes" : "no") + "): " + (Kept(st, at, "fort") == 1 ? "held" : "not held") + "; ";
                }
                FirstHealResult const wave = FirstHeal(kWaveStep);
                uint32 const fortNonCrit = wave.found && !wave.crit && Kept(st, kWaveStep, "fort") == 1 ? 1 : 0;
                bool const waveStaged = wave.found && !wave.crit;
                // Vigor: the six heals.
                uint32 vigor = 0;
                uint32 const vigorSteps[] = { kWaveStep, kGreaterStep, kSurgeStep, kRiptideStep, kLifeStep, kRainStep };
                for (uint32 step : vigorSteps)
                {
                    FirstHealResult const heal = FirstHeal(step);
                    int64 const want = VigorWant(percent, heal.amount, Kept(st, step, "maxHealth"), Kept(st, step, "cur"));
                    int64 const got = Kept(st, step, "vigor");
                    bool ok = heal.found && got >= want - 1 && got <= want + 1 && want > 0;
                    if (step == kSurgeStep)
                    {
                        ok = ok && got >= Kept(st, kGreaterStep, "vigor");
                    }
                    if (step == kRiptideStep)
                    {
                        // the tick's Vigor against the periodic heal as logged (crit included), as the direct heals are
                        FirstHealResult const tickLog = FirstTick(kTickStep);
                        int64 const tickWant = VigorWant(percent, tickLog.amount, Kept(st, kTickStep, "maxHealth"), 0);
                        int64 const tickGot = Kept(st, kTickReadStep, "vigor");
                        ok = ok && tickLog.found && tickGot >= tickWant - 1 && tickGot <= tickWant + 1 && tickWant > 0;
                        detail += "Riptide's tick logged " + U(tickLog.amount) + " (the holder's amount " + std::to_string(Kept(st, kTickReadStep, "tick")) + "): Vigor " +
                                  std::to_string(tickGot) + " for a wanted " + std::to_string(tickWant) + "; ";
                    }
                    vigor += ok ? 1 : 0;
                    detail += "Vigor after " + U(SpellOf(step)) + " " + std::to_string(got) + " for a wanted " + std::to_string(want) + " (heal " +
                              U(heal.amount) + ", maximum " + std::to_string(Kept(st, step, "maxHealth")) + ", held before " + std::to_string(Kept(st, step, "cur")) + "); ";
                }
                // Earth Shield's heals: no Vigor.
                std::vector<HealLog> const shield = HealsOf(kShieldStep, kEarthShieldHeal);
                int64 const procVigor = Kept(st, kShieldStep, "vigors");
                bool const ok = waveStaged && !shield.empty() && fortCrit == 5 && fortNonCrit == 0 && vigor == 6 && procVigor == 0;
                std::string const line = "fortCrit=" + U(fortCrit) + "/5,fortNonCrit=" + U(fortNonCrit) + ",vigor=" + U(vigor) + "/6,procVigor=" + std::to_string(procVigor);
                return line + (ok ? "(OK: " : "(BUG: ") + std::string("a critical heal of his gives its ally Ancestral Fortitude for 15 s, one that did not crit gives none, every heal but a proc's raises the ally's "
                       "maximum health by ") + std::to_string(percent) + " percent of the heal, added to the Vigor held, up to a tenth of it, and Earth Shield's heals (" +
                       U(uint32(shield.size())) + " landed) give none: " + detail + ")";
            }

        private:
            static constexpr uint32 kRankTwo = 16235;
            static constexpr uint32 kFortitude = 16236;
            static constexpr uint32 kVigor = 105284;
            static constexpr uint32 kHealingRainSpell = 73920;
            static constexpr uint32 kSteps = 10;
            static constexpr uint32 kWaveStep = 1;
            static constexpr uint32 kGreaterStep = 2;
            static constexpr uint32 kSurgeStep = 3;
            static constexpr uint32 kRiptideStep = 4;
            static constexpr uint32 kTickStep = 5;
            static constexpr uint32 kTickReadStep = 6;
            static constexpr uint32 kLifeStep = 7;
            static constexpr uint32 kRainStep = 8;
            static constexpr uint32 kShieldStep = 9;
            static constexpr float kAheadYards = 15.0f;        ///< the friend's distance ahead of him, in his +y direction

            bool m_staged = false;

            /// The heal step k casts.
            static uint32 SpellOf(uint32 k)
            {
                static uint32 const spells[] = { 0, kHealingWave, kGreaterHealingWave, kHealingSurge, kRiptide, kRiptide, kRiptide, kUnleashLifeSpell, kHealingRainSpell, kEarthShield };
                return k < kSteps ? spells[k] : 0;
            }

            /// The time left on `unit`'s holder of `spell`; -1 when it holds none.
            static int64 HolderLeft(Unit* unit, uint32 spell)
            {
                SpellAuraHolder* holder = unit ? unit->Auras().GetSpellAuraHolder(spell) : NULL;
                return holder ? int64(holder->GetAuraDuration()) : -1;
            }

            /// How many holders of Vigor `unit` holds.
            static int64 VigorHolders(Unit* unit)
            {
                return unit && unit->Auras().GetSpellAuraHolder(kVigor) ? 1 : 0;
            }

            /// The Vigor a heal of `heal` wants: the Vigor `held` plus the percent of the heal held to a tenth of `maxHealth`, the
            /// sum held to the same tenth.
            static int64 VigorWant(int64 percent, uint32 heal, int64 maxHealth, int64 held)
            {
                int64 const cap = maxHealth / 10;
                return std::min<int64>(std::max<int64>(0, held) + std::min<int64>(int64(heal) * percent / 100, cap), cap);
            }

            /// Earth Shield's three steps: the Camel's swings at the friend with his health halved and the heal's cooldown
            /// taken off before each, after the shield is cast at the friend (the act already took the friend's auras off).
            void ShieldStep(Player& p, Player& friendPlayer, Creature* camel, std::map<std::string, int64>& reads)
            {
                HalveHealth(&friendPlayer);
                SetCrit(p, false);
                p.Casting().RemoveSpellCooldown(kEarthShield, true);
                p.CastSpell(&friendPlayer, kEarthShield, true);
                m_rec.Note("Earth Shield cast at the friend, triggered, his crit none");
                for (uint32 swing = 0; swing < 2; ++swing)
                {
                    HalveHealth(&friendPlayer);
                    friendPlayer.Casting().RemoveSpellCooldown(kEarthShieldHeal, true);
                    camel->Combat().AttackerStateUpdate(&friendPlayer);
                }
                reads["swings"] = 2;
                m_rec.Note("two swings of the Camel at the friend, his health halved and the heal's cooldown taken off before each");
            }

            /// The heals of `spell` the friend took in step k's windows.
            std::vector<HealLog> HealsOf(uint32 k, uint32 spell) const
            {
                return HealLogsOf(k, spell, m_friend);
            }

            struct FirstHealResult
            {
                bool found = false;
                bool crit = false;
                uint32 amount = 0;
            };

            /// The first tick of Riptide's heal over time on the friend in step k's windows, from the periodic log (its amount
            /// as logged, whether it crit).
            FirstHealResult FirstTick(uint32 k) const
            {
                FirstHealResult first;
                std::vector<std::string> const windows = StepWindows(k);
                for (size_t w = 0; w < windows.size() && !first.found; ++w)
                {
                    std::vector<Recorder::Seen const*> logs = m_rec.SeenIn(windows[w], SMSG_PERIODICAURALOG);
                    for (size_t i = 0; i < logs.size() && !first.found; ++i)
                    {
                        if (logs[i]->payload.empty())
                        {
                            continue;
                        }
                        std::vector<std::string> const fields = Trace::CombatLogFields(SMSG_PERIODICAURALOG, &logs[i]->payload[0], logs[i]->payload.size(), m_rec.Roles());
                        for (size_t f = 0; f < fields.size() && !first.found; ++f)
                        {
                            std::string const head = ".tick." + U(kRiptide) + "=";
                            size_t const at = fields[f].find(head);
                            unsigned amount = 0, crit = 0;
                            if (at != std::string::npos && sscanf(fields[f].c_str() + at + head.size(), "%u/%u/", &amount, &crit) == 2)
                            {
                                first.found = true;
                                first.crit = crit != 0;
                                first.amount = amount;
                            }
                        }
                    }
                }
                return first;
            }

            /// The first heal step k's own spell dealt the friend, in the step's windows.
            FirstHealResult FirstHeal(uint32 k) const
            {
                FirstHealResult first;
                std::vector<HealLog> const logs = HealsOf(k, k == kRainStep ? uint32(73921) : SpellOf(k));
                if (!logs.empty())
                {
                    first.found = true;
                    first.crit = logs[0].crit;
                    first.amount = logs[0].heal;
                }
                return first;
            }
        };
    }

    void RegisterShamanAncestralHealingScenarios(Runner& r)
    {
        r.Register(new ShamanAncestralHealing());
    }
}
