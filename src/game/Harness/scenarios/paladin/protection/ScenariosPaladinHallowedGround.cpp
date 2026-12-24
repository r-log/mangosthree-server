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
#include "Harness/scenarios/paladin/protection/ProtectionPathPrints.h"

#include <algorithm>
#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosPaladinHallowedGround.cpp
 * @brief The scenario of Hallowed Ground (2183): the mana Consecration takes without the talent and with its second
 * rank.
 */

namespace Harness
{
    using namespace PaladinScenarios;

    namespace
    {
        /// The fingerprints of what scenario 2183 casts or puts on him beyond the prints of the Protection path:
        /// Reckoning (20179), a talent of its path, with the buff it casts (20178) and its extra attack (32746),
        /// Consecration (26573) and what it triggers (82366, its tick 81297), as prints.py writes them from the client
        /// data.
        std::vector<SpellPrint> const& HallowedGroundPrints()
        {
            static std::vector<SpellPrint> const prints = ProtectionPathPrints(
            {
// 20179: 26 fields, fnv d4471381
{ 20179, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 20178 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 20178: 26 fields, fnv 75fb8f1f
{ 20178, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 32746 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 32746: 26 fields, fnv 5fc40f4e
{ 32746, { { "eff0.present", 1 }, { "eff0.Effect", 19 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 26573: 49 fields, fnv cf87320c
{ 26573, { { "eff0.present", 0 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 226 }, { "eff1.EffectAuraPeriod", 1000 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRadiusIndex_0", 14 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.ImplicitTarget_1", 16 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 64 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectRadiusIndex_1", 14 }, { "eff2.EffectTriggerSpell", 82366 }, { "eff2.ImplicitTarget_0", 18 }, { "eff2.EffectIndex", 2 } } },
// 82366: 26 fields, fnv d61bc01c
{ 82366, { { "eff0.present", 0 }, { "eff1.present", 0 }, { "eff2.present", 1 }, { "eff2.Effect", 28 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 43499 }, { "eff2.EffectMiscValue_1", 3002 }, { "eff2.EffectRadiusIndex_1", 14 }, { "eff2.ImplicitTarget_0", 18 }, { "eff2.EffectIndex", 2 } } },
// 81297: 26 fields, fnv 7c561fe3
{ 81297, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectBonusCoefficient", 1021128475 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_1", 14 }, { "eff0.ImplicitTarget_0", 87 }, { "eff0.ImplicitTarget_1", 16 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /**
         * S2183 `paladin-hallowed-ground-cost`: a level 85 human paladin of the Protection path with two points of
         * Reckoning (20179) where Hallowed Ground (84633) stands in the full path, taught Consecration (26573), and a
         * Camel three yards ahead. Three steps 2.5 s apart, each acting at its start: step 0 casts Consecration with
         * his mana full, and reads the mana it took; step 1 teaches him Hallowed Ground rank 2 by call (the rank is
         * listed in SpellsLearnedLater: it is no rank of the stage's path) and puts his mana full again; step 2 casts
         * Consecration again and reads the mana it took. Each cost is read as a whole percent of his base mana.
         *
         * `hallowedGroundCost`: `cost=<percent>/<percent>`. The client data gives Consecration 55 percent of base mana
         * and Hallowed Ground's rank 2 a percent modifier of -80 on it (aura 108, misc 14): OK at `cost=55/11`, on
         * both builds (a check; no fix is planned). A second number of 55 reads that the talent's aura does not reach
         * him. INVALID when a cast was refused or the talent did not hold at step 1.
         */
        class PaladinHallowedGroundCost : public PaladinSealScenario
        {
        public:
            PaladinHallowedGroundCost()
                : PaladinSealScenario("paladin-hallowed-ground-cost", 2183, "hallowedGroundCost") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kConsecration }; }

            /// The path without Hallowed Ground rank 2, two points of Reckoning in its place (the points before each
            /// later tier stay as the full path has them).
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                std::vector<uint32> path = ProtPath();
                std::replace(path.begin(), path.end(), kHallowedGroundRankTwo, kReckoningRankTwo);
                return PaladinTalents(path);
            }

            std::vector<uint32> SpellsLearnedLater() const override { return { kHallowedGroundRankTwo }; }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    steps.push_back(Wait(kStepMs));
                }
                return steps;
            }

            std::vector<SpellPrint> Prints() const override { return HallowedGroundPrints(); }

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
                if (k == kTeachStep)
                {
                    // taught after the stage read: a rank spell of a talent spends no point of the stage
                    p->learnSpell(kHallowedGroundRankTwo, false);
                    reads["taught"] = p->HasSpell(kHallowedGroundRankTwo) ? 1 : 0;
                    reads["aura"] = Holds(p, kHallowedGroundRankTwo);
                    return;
                }
                ReadyCast(*p, kConsecration);
                int64 const before = int64(p->GetPower(POWER_MANA));
                int64 const base = int64(p->GetCreateMana());
                reads["cast"] = CastAsHandler(p, kConsecration, camel, uint8(k + 1)) ? 1 : 0;
                int64 const taken = before - int64(p->GetPower(POWER_MANA));
                reads["taken"] = taken;
                reads["base"] = base;
                reads["percent"] = base > 0 ? (taken * 100 + base / 2) / base : -1;
                p->Combat().AttackStop();
                m_rec.Note("step " + U(k) + ": Consecration took " + std::to_string(taken) + " mana of a base of " +
                           std::to_string(base));
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " +
                           U(uint32(kSteps)) + ")";
                }
                if (Kept(st, kTeachStep, "taught") != 1)
                {
                    return "INVALID(Hallowed Ground rank 2 was not taught)";
                }
                for (uint32 k : { kFirstCastStep, kSecondCastStep })
                {
                    if (Kept(st, k, "cast") == 0 || CastFailedResult(k, kConsecration) != -1)
                    {
                        return "INVALID(the Consecration of step " + U(k) + " was refused)";
                    }
                }
                int64 const without = Kept(st, kFirstCastStep, "percent");
                int64 const with = Kept(st, kSecondCastStep, "percent");
                std::string const value = "cost=" + std::to_string(without) + "/" + std::to_string(with);
                bool const ok = without == kFullPercent && with == kWithTalentPercent;
                std::string const detail =
                    "Consecration takes 55 percent of his base mana, and 11 percent once Hallowed Ground rank 2 "
                    "(a percent modifier of -80 on its cost) stands on him; the aura read " +
                    std::string(Kept(st, kTeachStep, "aura") == 1 ? "held" : "absent") + " after it was taught";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kConsecration = 26573;
            /// Hallowed Ground rank 2 and Reckoning rank 2: the talent ranks of the path's two replaced points.
            static constexpr uint32 kHallowedGroundRankTwo = 84633;
            static constexpr uint32 kReckoningRankTwo = 20179;
            /// Consecration's cost, and with Hallowed Ground rank 2, in whole percents of base mana.
            static constexpr int64 kFullPercent = 55;
            static constexpr int64 kWithTalentPercent = 11;
            static constexpr uint32 kStepMs = 2500;
            static constexpr uint32 kFirstCastStep = 0;
            static constexpr uint32 kTeachStep = 1;
            static constexpr uint32 kSecondCastStep = 2;
            static constexpr size_t kSteps = 3;
        };
    }

    void RegisterPaladinHallowedGroundScenarios(Runner& r)
    {
        r.Register(new PaladinHallowedGroundCost());
    }
}
