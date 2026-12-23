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

#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosShamanFrozenPower.cpp
 * @brief Frozen Power's root (1713): a Frost Shock used from 15 yards or more roots its target.
 */

namespace Harness
{
    using namespace ShamanScenarios;

    namespace
    {
        /// The fingerprints of Frozen Power rank 2 (63374) and rank 1 (63373), Frost Shock (8056), Freeze (63685, a proc holder on
        /// the Camel) and Precision (13843), as prints.py writes them from the client data.
        std::vector<SpellPrint> const& FrozenPowerPrints()
        {
            static std::vector<SpellPrint> const prints =
            {
                // 63374: 49 fields, fnv 0a6026b2
                { 63374, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 23 }, { "eff0.EffectSpellClassMask.Flags", 16777216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 17179869184 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 63373: 49 fields, fnv fb054daa
                { 63373, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 23 }, { "eff0.EffectSpellClassMask.Flags", 16777216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 50 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 17179869184 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 8056: 49 fields, fnv a2b6460a
                { 8056, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 11 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 2 }, { "eff1.EffectBasePoints", 88 }, { "eff1.EffectBonusCoefficient", 1053139403 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectDieSides", 7 }, { "eff1.EffectRealPointsPerLevel", 1067030938 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 63685: 26 fields, fnv 73c31df7
                { 63685, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 26 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 7 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 13843: 49 fields, fnv c66a1548
                { 13843, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 54 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 55 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
            };
            return prints;
        }

        /**
         * S1713 `shaman-frozen-power-root`: the Enhancement stage (a level 85 dwarf shaman at 3000 spell power, Focused Strikes
         * learnt, the stage's holders printed), Frost Shock (8056) learnt as the stage learns its spells, Precision (13843)
         * put on him before each shock so that none misses, and two Camels: the first 20 yards ahead of him, the second 5
         * yards ahead. Frozen Power rank 2 (63374) is put on him by
         * call. Steps (each a Frost Shock (8056) at a Camel, the shock's category cooldown taken off him by call first, read
         * 0.5 s after it for Freeze (63685) on the Camel, which is taken off again at the read):
         *  1-5. five shocks at the far Camel (20 yards), rank 2;
         *  6-10. five shocks at the near Camel (5 yards), rank 2;
         *  11. a wait whose act takes rank 2 off him and puts rank 1 (63373) on him by call;
         *  12-21. ten shocks at the far Camel, rank 1.
         * Shocks roll spell hit, so every count is of the shocks that landed (their SPELL_GO lists no miss).
         *
         * `frozenPower`: `frozenPower=far=<roots>/<landed>,near=<roots>/<landed>,r1=<roots>`, a root being Freeze held on the
         * Camel 0.5 s after a landed shock. OK when at least three far and three near shocks landed, every landed far shock
         * rooted, no near one did, and the staging held (the rank held, the far Camel 15 yards or more away and the near one
         * under 15). Rank 1's roots are counted, not judged: its chance is 50 percent (63373 effect 1), a roll. The master
         * (world 034: the row that reached the legacy branch is gone) roots nothing: BUG at `far=0/5,near=0/5,r1=0`.
         */
        class ShamanFrozenPowerRoot : public EnhancementProofScenario
        {
        public:
            ShamanFrozenPowerRoot() : EnhancementProofScenario("shaman-frozen-power-root", 1713, "frozenPower") {}

        protected:
            uint32 CasterAura() const override { return kPrecisionAura; }
            uint32 CastEveryMs() const override { return kEveryMs; }
            uint32 CastReadMs() const override { return kReadMs; }
            std::vector<std::pair<float, float> > ExtraTargets() const override { return { { -15.0f, 0.0f } }; }
            float TargetDistance() const override { return kFarYards; }
            std::vector<uint32> Spells() const override { return { kFrostShock }; }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    if (k == kSwitchStep)
                    {
                        steps.push_back(Wait(kEveryMs));
                        continue;
                    }
                    Step step = AuraCast(kFrostShock, 0);
                    step.clearCooldown = true;
                    step.refusal = true;
                    step.target = IsNear(k) ? kNearCamel : kFarCamel;
                    steps.push_back(step);
                }
                return steps;
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = EnhancementPrintsFor({});
                prints.insert(prints.end(), FrozenPowerPrints().begin(), FrozenPowerPrints().end());
                return prints;
            }

            /// Rank 2 put on him by call (the stage teaches no talent but Focused Strikes).
            void AfterStage(Player& p) override
            {
                EnhancementProofScenario::AfterStage(p);
                PutAura(&p, kFrozenPowerRankTwo, &p);
                m_rec.Note("Frozen Power rank 2 put on him by call: " + std::string(Holds(&p, kFrozenPowerRankTwo) ? "held" : "not held"));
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
                    if (k != kSwitchStep)
                    {
                        reads["root"] = Holds(camel, kFreeze);
                        reads["rank2"] = Holds(p, kFrozenPowerRankTwo);
                        reads["rank1"] = Holds(p, kFrozenPowerRankOne);
                        reads["yards"] = int64(p->Where().DistanceTo(camel->Where()));
                        m_rec.Note("the Camel " + std::to_string(reads["yards"]) + " yards away: " + U(kFreeze) + (reads["root"] ? " held" : " not held") +
                                   "; rank 2 " + (reads["rank2"] ? "held" : "not held") + ", rank 1 " + (reads["rank1"] ? "held" : "not held"));
                        camel->Auras().RemoveAurasDueToSpell(kFreeze);
                    }
                    return;
                }
                reads["ran"] = 1;
                if (k == kSwitchStep)
                {
                    p->Auras().RemoveAurasDueToSpell(kFrozenPowerRankTwo);
                    PutAura(p, kFrozenPowerRankOne, p);
                    reads["rank1"] = Holds(p, kFrozenPowerRankOne);
                    m_rec.Note(std::string("rank 2 taken off him, rank 1 put on him by call: ") + (reads["rank1"] ? "held" : "not held"));
                }
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                bool staged = Kept(st, kSwitchStep, "rank1") == 1;
                uint32 farLanded = 0, farRoots = 0, nearLanded = 0, nearRoots = 0, rankOneRoots = 0, rankOneLanded = 0;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    if (k == kSwitchStep)
                    {
                        continue;
                    }
                    bool const rankOne = k > kSwitchStep;
                    bool const closeShot = IsNear(k);
                    staged = staged && Kept(st, k, "rank2") == (rankOne ? 0 : 1) && Kept(st, k, "rank1") == (rankOne ? 1 : 0) &&
                             (closeShot ? Kept(st, k, "yards") < kMinYards : Kept(st, k, "yards") >= kMinYards);
                    bool const landed = st.seen[k].goSeen && !st.seen[k].missed;
                    bool const root = Kept(st, k, "root") == 1;
                    if (rankOne)
                    {
                        rankOneLanded += landed ? 1 : 0;
                        rankOneRoots += landed && root ? 1 : 0;
                    }
                    else if (closeShot)
                    {
                        nearLanded += landed ? 1 : 0;
                        nearRoots += landed && root ? 1 : 0;
                    }
                    else
                    {
                        farLanded += landed ? 1 : 0;
                        farRoots += landed && root ? 1 : 0;
                    }
                }
                bool const ok = staged && farLanded >= 3 && nearLanded >= 3 && farRoots == farLanded && nearRoots == 0;
                std::string const value = "frozenPower=far=" + U(farRoots) + "/" + U(farLanded) + ",near=" + U(nearRoots) + "/" + U(nearLanded) +
                                          ",r1=" + U(rankOneRoots);
                std::string const detail =
                    "Frozen Power (" + U(kFrozenPowerRankTwo) + ") roots the target of a Frost Shock (" + U(kFrostShock) + ") used from 15 yards or more: "
                    "every landed far shock of rank 2 roots it with Freeze (" + U(kFreeze) + "), no near one does; rank 1's " + U(rankOneRoots) + " roots of " +
                    U(rankOneLanded) + " landed shocks are a 50 percent roll, counted, not judged" +
                    (staged ? std::string() : std::string("; the staging did not hold (the rank held or the Camels' distances)"));
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// Whether step k shoots the near Camel (steps 6 to 10).
            static bool IsNear(uint32 k)
            {
                return k >= kFarShocks && k < kFarShocks + kNearShocks;
            }

            static constexpr uint32 kFrostShock = 8056;
            static constexpr uint32 kFreeze = 63685;                   ///< the root: 5 s, 15 yards in its effect 0
            static constexpr uint32 kFrozenPowerRankOne = 63373;       ///< effect 1: 50 percent
            static constexpr uint32 kFrozenPowerRankTwo = 63374;       ///< effect 1: 100 percent
            static constexpr float kFarYards = 20.0f;
            static constexpr int64 kMinYards = 15;
            static constexpr uint32 kFarCamel = 0;
            static constexpr uint32 kNearCamel = 1;                    ///< the extra Camel, 5 yards ahead
            static constexpr uint32 kFarShocks = 5;
            static constexpr uint32 kNearShocks = 5;
            static constexpr uint32 kRankOneShocks = 10;
            static constexpr uint32 kSwitchStep = kFarShocks + kNearShocks;
            static constexpr uint32 kSteps = kSwitchStep + 1 + kRankOneShocks;
            static constexpr uint32 kEveryMs = 2400;
            static constexpr uint32 kReadMs = 500;
        };
    }

    void RegisterShamanFrozenPowerScenarios(Runner& r)
    {
        r.Register(new ShamanFrozenPowerRoot());
    }
}
