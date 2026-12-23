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
#include "data/world/ObjectMgr.h"

#include <cmath>
#include <cstdio>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosShamanResurgence.cpp
 * @brief Resurgence (1722): with Water Shield up, a critical heal returns mana by the heal's share.
 */

namespace Harness
{
    using namespace ShamanScenarios;

    namespace
    {
        /// The fingerprints of Resurgence rank 2 (16196), its energize (101033), Water Shield (52127) with its orb (52128) and
        /// the six heals the scenario casts (Healing Wave 331, Healing Surge 8004, Chain Heal 1064, Riptide 61295, Unleash
        /// Life 73685, Greater Healing Wave 77472), as prints.py writes them from the client data.
        std::vector<SpellPrint> const& ResurgencePrints()
        {
            static std::vector<SpellPrint> const prints =
            {
                // 16196: 26 fields, fnv 38b78d16
                { 16196, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 64 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 101033: 26 fields, fnv 02c5ce48
                { 101033, { { "eff0.present", 1 }, { "eff0.Effect", 30 }, { "eff0.EffectBasePoints", 40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRealPointsPerLevel", 1077936128 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 52127: 49 fields, fnv 7a1e3d3b
                { 52127, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 40 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRealPointsPerLevel", 1077936128 }, { "eff0.EffectTriggerSpell", 52128 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 85 }, { "eff1.EffectBasePoints", 10 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 52128: 26 fields, fnv b2a06b8a
                { 52128, { { "eff0.present", 1 }, { "eff0.Effect", 30 }, { "eff0.EffectBasePoints", 40 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRealPointsPerLevel", 1077936128 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 331: 26 fields, fnv aa4b5bdb
                { 331, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 33 }, { "eff0.EffectBonusCoefficient", 1050320830 }, { "eff0.EffectChainAmplitude", 1045220557 }, { "eff0.EffectDieSides", 11 }, { "eff0.EffectRealPointsPerLevel", 1060320051 }, { "eff0.ImplicitTarget_0", 45 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 8004: 26 fields, fnv a93c29ef
                { 8004, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 161 }, { "eff0.EffectBonusCoefficient", 1056394183 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 25 }, { "eff0.EffectRealPointsPerLevel", 1071225242 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 1064: 26 fields, fnv 49ad2047
                { 1064, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 319 }, { "eff0.EffectBonusCoefficient", 1051931443 }, { "eff0.EffectChainAmplitude", 1060320051 }, { "eff0.EffectChainTargets", 4 }, { "eff0.EffectDieSides", 49 }, { "eff0.EffectRealPointsPerLevel", 1075838976 }, { "eff0.ImplicitTarget_0", 45 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 61295: 72 fields, fnv 2851010d
                { 61295, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 638 }, { "eff0.EffectBonusCoefficient", 1047770694 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 53 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 8 }, { "eff1.EffectAuraPeriod", 3000 }, { "eff1.EffectBasePoints", 133 }, { "eff1.EffectBonusCoefficient", 1038509670 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 21 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.EffectBasePoints", 25 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectIndex", 2 } } },
                // 73685: 72 fields, fnv bd8e64e0
                { 73685, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 479 }, { "eff0.EffectBonusCoefficient", 1045287666 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 41 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 448 }, { "eff1.EffectSpellClassMask.Flags2", 65552 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 108 }, { "eff2.EffectBasePoints", 20 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 22 }, { "eff2.EffectSpellClassMask.Flags2", 16 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                // 77472: 26 fields, fnv 15b43baa
                { 77472, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 33 }, { "eff0.EffectBonusCoefficient", 1064799568 }, { "eff0.EffectChainAmplitude", 1045220557 }, { "eff0.EffectDieSides", 11 }, { "eff0.EffectRealPointsPerLevel", 1060320051 }, { "eff0.ImplicitTarget_0", 45 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            };
            return prints;
        }

        /**
         * S1722 `shaman-resurgence`: the Restoration stage, Resurgence rank 2 (16196) put on him by call with himself as its
         * caster, Water Shield (52127) cast at himself, triggered, and his friend 15 yards away in his group at half health.
         * His spell crit is made certain (SetCrit) before every heal, and his mana is set to half its maximum before each,
         * so that no restore is held back by a full bar. Eight steps of 2.5 s (the first of 1.5 s), each acting at its start
         * and read at its end: 1. the stage (Resurgence and Water Shield put on); 2 to 7. one critical heal each at the
         * friend, triggered, with its cooldown taken off by call: Healing Wave, Greater Healing Wave, Healing Surge, Riptide,
         * Unleash Life (the buff it leaves on him taken off after the cast), Chain Heal; 8. Water Shield taken off him and
         * one more critical Healing Wave. Each step's energize logs of 101033 and 52128 are read from its own windows.
         *
         * V is 101033's value at his level by the client's rule (the SpellScaling coefficient 5.175 times the gtSpellScaling
         * value of class -1 at level 85, its integer); the want of each heal is round(V x f) with f 1, 1, 0.6, 0.6, 0.6, 0.333
         * (the 4.2.0 text's full amount for the two waves, three fifths for Healing Surge, Riptide and Unleash Life, a third
         * for Chain Heal), one point of tolerance.
         *
         * `resurgence`: `mana=<n>/6:<amounts>,orbs=<orbs of 52128 in steps 2 to 7>,charges=<Water Shield's charges at step 7's
         * read>,noShield=<energizes of 101033 and 52128 in step 8>`. OK at `mana=6/6:<V>,<V>,<0.6V>,<0.6V>,<0.6V>,<0.333V>,
         * orbs=0,charges=3,noShield=0`. The master's Resurgence branch casts Water Shield's orb (52128) at each of those crits
         * (Healing Surge on a 60 percent roll, Chain Heal on a 30 percent roll) and never 101033: BUG at `mana=0/6,orbs=<4 to
         * 6>,charges=3,noShield=0`.
         */
        class ShamanResurgence : public RestorationProofScenario
        {
        public:
            ShamanResurgence() : RestorationProofScenario("shaman-resurgence", 1722, "resurgence") {}

        protected:
            std::vector<uint32> Spells() const override
            {
                return { kWaterShield, kHealingWave, kHealingSurge, kChainHealSpell, kRiptide, kGreaterHealingWave };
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
                std::vector<Step> steps;
                steps.push_back(Wait(kStageMs));
                for (uint32 k = 1; k < kSteps; ++k)
                {
                    steps.push_back(Wait(kStepMs));
                }
                return steps;
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = RestorationPrintsFor({});
                prints.insert(prints.end(), ResurgencePrints().begin(), ResurgencePrints().end());
                return prints;
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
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
                    reads["charges"] = ChargesOfHolder(p, kWaterShield);
                    if (k == 0)
                    {
                        reads["rank"] = Holds(p, kResurgenceRankTwo);
                        reads["shield"] = Holds(p, kWaterShield);
                    }
                    if (k == kSteps - 1)
                    {
                        LeaveTheGroup(p);
                    }
                    return;
                }
                reads["ran"] = 1;
                bool const here = m_staged && friendPlayer && friendPlayer->GetGroup() == m_group.get();
                reads["staged"] = here ? 1 : 0;
                if (!here)
                {
                    m_rec.Note("the friend was not staged as wanted");
                    return;
                }
                if (k == 0)
                {
                    PutAura(p, kResurgenceRankTwo, p);
                    p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                    p->CastSpell(p, kWaterShield, true);
                    reads["value"] = ScaledValue(*p, kEnergize);
                    m_rec.Note("Resurgence rank 2 put on him by call; Water Shield cast at himself, triggered; the energize's value at his level by the client's rule " +
                               std::to_string(Kept(st, 0, "value")));
                    return;
                }
                HalveHealth(friendPlayer);
                p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA) / 2);
                SetCrit(*p, true);
                if (k == kNoShieldStep)
                {
                    p->Auras().RemoveAurasDueToSpell(kWaterShield);
                    m_rec.Note(std::string("Water Shield taken off him: ") + (p->Auras().HasAura(kWaterShield) ? "still held" : "gone"));
                }
                uint32 const spell = SpellOf(k);
                p->Casting().RemoveSpellCooldown(spell, true);
                m_rec.Note("a critical heal of " + U(spell) + " at the friend, triggered, his mana at half its maximum");
                p->CastSpell(friendPlayer, spell, true);
                if (spell == kUnleashLifeSpell)
                {
                    p->Auras().RemoveAurasDueToSpell(kUnleashLifeSpell);
                    p->Casting().RemoveSpellCooldown(kUnleashLifeSpell, true);
                }
            }

            std::string Own(St const& st) const override
            {
                int64 const value = Kept(st, 0, "value");
                if (!AllStepsRan(st, kSteps) || Kept(st, 0, "staged") != 1 || Kept(st, 0, "rank") != 1 || Kept(st, 0, "shield") != 1 || value <= 0)
                {
                    return "BUG(staging: the steps did not all run, or the friend, Resurgence, Water Shield or the energize's value were not staged as wanted)";
                }
                uint32 landed = 0;
                std::string amounts;
                std::string detail;
                for (uint32 k = 1; k + 1 < kSteps; ++k)
                {
                    std::string const logged = EnergizeAmounts(k, kEnergize);
                    int64 const want = int64(std::lround(double(value) * Factor(k)));
                    unsigned int amount = 0;
                    bool const one = !logged.empty() && logged.find('+') == std::string::npos && sscanf(logged.c_str(), "%u", &amount) == 1;
                    bool const ok = one && int64(amount) >= want - 1 && int64(amount) <= want + 1;
                    landed += ok ? 1 : 0;
                    amounts += (amounts.empty() ? "" : ",") + (one ? logged : std::string("none"));
                    detail += U(SpellOf(k)) + ": " + (one ? logged : std::string("no single energize")) + " for a wanted " + std::to_string(want) + " (" +
                              (ok ? "so" : "not so") + "); ";
                }
                uint32 orbs = 0;
                for (uint32 k = 1; k + 1 < kSteps; ++k)
                {
                    std::string const logged = EnergizeAmounts(k, kOrb);
                    orbs += logged.empty() ? 0 : 1 + uint32(std::count(logged.begin(), logged.end(), '+'));
                }
                std::string const none1 = EnergizeAmounts(kNoShieldStep, kEnergize);
                std::string const none2 = EnergizeAmounts(kNoShieldStep, kOrb);
                uint32 const noShield = (none1.empty() ? 0 : 1 + uint32(std::count(none1.begin(), none1.end(), '+'))) +
                                        (none2.empty() ? 0 : 1 + uint32(std::count(none2.begin(), none2.end(), '+')));
                int64 const charges = Kept(st, kNoShieldStep - 1, "charges");
                bool const ok = landed == kHeals && orbs == 0 && charges == 3 && noShield == 0;
                std::string const line = "mana=" + U(landed) + "/" + U(kHeals) + (landed ? ":" + amounts : std::string()) + ",orbs=" + U(orbs) +
                                         ",charges=" + std::to_string(charges) + ",noShield=" + U(noShield);
                return line + (ok ? "(OK: " : "(BUG: ") + std::string("a critical heal of his, with Water Shield up and Resurgence rank 2, returns the energize's value ") +
                       std::to_string(value) + " times the heal's share (" + detail + "); no Water Shield orb is cast and the shield keeps its charges; with the shield off a critical heal returns nothing)";
            }

        private:
            static constexpr uint32 kWaterShield = 52127;
            static constexpr uint32 kOrb = 52128;
            static constexpr uint32 kEnergize = 101033;
            static constexpr uint32 kResurgenceRankTwo = 16196;
            static constexpr uint32 kStageMs = 1500;
            static constexpr uint32 kStepMs = 2500;
            static constexpr uint32 kSteps = 8;
            static constexpr uint32 kHeals = 6;
            static constexpr uint32 kNoShieldStep = 7;
            static constexpr float kAheadYards = 15.0f;        ///< the friend's distance ahead of him, in his +y direction

            bool m_staged = false;

            /// The heal step k casts: Healing Wave, Greater Healing Wave, Healing Surge, Riptide, Unleash Life, Chain Heal,
            /// then Healing Wave with the shield off.
            static uint32 SpellOf(uint32 k)
            {
                static uint32 const spells[] = { 0, kHealingWave, kGreaterHealingWave, kHealingSurge, kRiptide, kUnleashLifeSpell, kChainHealSpell, kHealingWave };
                return k < kSteps ? spells[k] : 0;
            }

            /// The share of the energize step k's heal returns: the 4.2.0 text's amounts.
            static double Factor(uint32 k)
            {
                static double const factors[] = { 0.0, 1.0, 1.0, 0.6, 0.6, 0.6, 0.333, 0.0 };
                return k < kSteps ? factors[k] : 0.0;
            }
        };
    }

    void RegisterShamanResurgenceScenarios(Runner& r)
    {
        r.Register(new ShamanResurgence());
    }
}
