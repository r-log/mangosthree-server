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

#include "Harness/scenarios/deathknight/DeathKnightScenarioHelpers.h"
#include "entities/creature/Creature.h"
#include "entities/player/Player.h"
#include "entities/unit/UnitAuras.h"
#include "entities/unit/UnitCombat.h"

#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosDeathKnightButchery.cpp
 * @brief The scenario of Butchery's runic power for a kill (2325).
 */

namespace Harness
{
    namespace
    {
        /**
         * S2325 `deathknight-butchery`: two Camels and a boar of level 10. He kills each in turn from no runic power,
         * with Butchery's first rank (48979) on him for the first, its second (49483) for the others: the runic power,
         * in tenths, right after each kill. `grey`: the boar gives no experience.
         *
         * OK at `rank1=100,rank2=200,grey=0`.
         */
        class DeathKnightButchery : public DeathKnightProofScenario
        {
        public:
            DeathKnightButchery()
                : DeathKnightProofScenario("deathknight-butchery", 2325, "butchery") {}

        protected:
            std::vector<std::pair<float, float> > ExtraTargets() const override
            {
                return { std::make_pair(0.0f, 2.0f), std::make_pair(0.0f, -2.0f) };
            }

            std::pair<uint32, uint32> ExtraTarget(size_t camel) const override
            {
                return camel == 1 ? std::make_pair(kGreyEntry, kGreyLevel)
                                  : std::make_pair(TargetEntry(), TargetLevel());
            }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps = { Wait(kActMs) };
                for (uint32 camel = 0; camel < 3; ++camel)
                {
                    Step kill = Kill(kActMs);
                    kill.target = camel;
                    steps.push_back(kill);
                }
                return steps;
            }

            std::vector<SpellPrint> Prints() const override
            {
                return DeathKnightPrints({
// 48979: 49 fields, fnv 9e75ee96
{ 48979, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 10 }, { "eff0.EffectSpellClassMask.Flags", 3 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 85 }, { "eff1.EffectBasePoints", 10 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 6 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 49483: 49 fields, fnv a513c0e4
{ 49483, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 200 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 10 }, { "eff0.EffectSpellClassMask.Flags", 3 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 85 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 6 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 50163: 26 fields, fnv 47732ab3
{ 50163, { { "eff0.present", 1 }, { "eff0.Effect", 30 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 6 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (k >= kSteps || !p)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (!atRead)
                {
                    st.seen[k].reads["power"] = RunicPower(*p);
                    return;
                }
                if (k == 0)
                {
                    PutAura(p, kRankOne);
                }
                else if (k == 1)
                {
                    p->Auras().RemoveAurasDueToSpell(kRankOne);
                    PutAura(p, kRankTwo);
                }
                SetRunicPower(*p, 0);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run)";
                }
                std::string const value = "rank1=" + std::to_string(Kept(st, 1, "power")) +
                                          ",rank2=" + std::to_string(Kept(st, 2, "power")) +
                                          ",grey=" + std::to_string(Kept(st, 3, "power"));
                bool const ok = value == "rank1=100,rank2=200,grey=0";
                std::string const detail = "Butchery gives 10 and 20 runic power for a kill that gives experience, "
                                           "none for another";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kRankOne = 48979;
            static constexpr uint32 kRankTwo = 49483;
            static constexpr uint32 kGreyEntry = 1984;              ///< a boar: the Camel has no level 10 stats
            static constexpr uint32 kGreyLevel = 10;
            static constexpr uint32 kActMs = 1500;
            static constexpr size_t kSteps = 4;
        };
    }

    void RegisterDeathKnightButcheryScenarios(Runner& r)
    {
        r.Register(new DeathKnightButchery());
    }
}
