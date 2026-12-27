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

#include "Harness/scenarios/hunter/HunterScenarioHelpers.h"

#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosHunterPosthaste.cpp
 * @brief Posthaste (2745): the speed that follows Disengage.
 */

namespace Harness
{
    namespace
    {
        /**
         * S2745 `hunter-posthaste`: a Marksmanship hunter with the second rank of Posthaste (83560), in combat with a
         * Camel. He disengages, then, the talent's aura taken off, disengages again. `speed` is the amount of 83559
         * after the first leap and `secs` its whole duration in seconds; `bare` is the amount after the second.
         *
         * OK at `speed=30,secs=4,bare=0`; BUG when Disengage gives no speed: `speed=0,secs=0,bare=0`.
         */
        class HunterPosthaste : public HunterProofScenario
        {
        public:
            HunterPosthaste() : HunterProofScenario("hunter-posthaste", 2745, "hunterPosthaste") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return TreeTalents(kMarksmanship, { kPosthaste });
            }

            std::vector<uint32> KitSpells() const override { return { kDisengage }; }

            std::vector<Step> Steps() const override
            {
                return std::vector<Step>(kSteps, WaitRead(kCastMs, kCastReadAtMs));
            }

            std::vector<SpellPrint> Prints() const override
            {
                return HunterPrints({
// 34948: 26 fields, fnv 34fadcc8
{ 34948, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 2048 }, { "eff0.EffectTriggerSpell", 35098 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 35098: 26 fields, fnv 1c0e8ee6
{ 35098, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 4295098368 }, { "eff0.EffectSpellClassMask.Flags2", 4194304 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 87326: 26 fields, fnv dd16271c
{ 87326, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 1 }, { "eff0.EffectSpellClassMask.Flags2", 33554432 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 76659: 49 fields, fnv 571b9cb8
{ 76659, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBonusCoefficient", 1074161254 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 126 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 210 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 76663: 72 fields, fnv e0230b8a
{ 76663, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.EffectBasePoints", 50 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectIndex", 2 } } },
// 19506: 49 fields, fnv e160f255
{ 19506, { { "eff0.present", 1 }, { "eff0.Effect", 65 }, { "eff0.EffectAura", 167 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 12 }, { "eff0.EffectRadiusIndex_1", 12 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 65 }, { "eff1.EffectAura", 166 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRadiusIndex_0", 12 }, { "eff1.EffectRadiusIndex_1", 12 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 83560: 72 fields, fnv 6f09a4b3
{ 83560, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", -120000 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 11 }, { "eff0.EffectSpellClassMask.Flags", 32 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 30 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.EffectBasePoints", 1 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectIndex", 2 } } },
// 83559: 26 fields, fnv 2ed39052
{ 83559, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 171 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 17582522880 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 781: 26 fields, fnv f20d3f75
{ 781, { { "eff0.present", 1 }, { "eff0.Effect", 138 }, { "eff0.EffectBasePoints", 75 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 200 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (!Mark(st, k, atRead) || k >= kSteps || !p || !camel)
                {
                    return;
                }
                if (atRead)
                {
                    SpellAuraHolder const* holder = p->Auras().GetSpellAuraHolder(kSpeed);
                    st.seen[k].reads["speed"] = holder ? AmountOf(*p, kSpeed, EFFECT_INDEX_0) : 0;
                    st.seen[k].reads["secs"] = holder ? holder->GetAuraMaxDuration() / 1000 : 0;
                    st.seen[k].reads["went"] = CastsSince(m_rec, m_from, *p, kDisengage) > 0 ? 1 : 0;
                    return;
                }
                PlanExploration(st, *p);
                HoldInCombat(*p, *camel);
                p->Auras().RemoveAurasDueToSpell(kSpeed);
                if (k == 1)
                {
                    p->Auras().RemoveAurasDueToSpell(kPosthaste);
                }
                ReadyCast(*p, kDisengage);
                m_from = m_rec.Packets().size();
                p->CastSpell(p, kDisengage, false);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(a step did not run)";
                }
                if (Kept(st, 0, "went") != 1 || Kept(st, 1, "went") != 1)
                {
                    return "INVALID(Disengage was refused)";
                }
                std::string const line = "speed=" + std::to_string(Kept(st, 0, "speed")) +
                                         ",secs=" + std::to_string(Kept(st, 0, "secs")) +
                                         ",bare=" + std::to_string(Kept(st, 1, "speed"));
                bool const ok = line == "speed=30,secs=4,bare=0";
                return line + (ok ? "(OK: " : "(BUG: ") + "Disengage is followed by Posthaste's speed)";
            }

        private:
            static constexpr uint32 kPosthaste = 83560;
            static constexpr uint32 kDisengage = 781;
            static constexpr uint32 kSpeed = 83559;
            static constexpr uint32 kCastMs = 5000;
            static constexpr uint32 kCastReadAtMs = 1000;
            static constexpr size_t kSteps = 2;
            size_t m_from = 0;
        };
    }

    void RegisterHunterPosthasteScenarios(Runner& r)
    {
        r.Register(new HunterPosthaste());
    }
}
