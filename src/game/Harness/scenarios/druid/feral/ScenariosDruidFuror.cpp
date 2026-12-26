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

#include "Harness/scenarios/druid/DruidScenarioHelpers.h"

#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosDruidFuror.cpp
 * @brief Furor: the energy a cat keeps over a shift (2376), and a bear's rage on entry and on leaving (2377).
 */

namespace Harness
{
    namespace
    {
        /**
         * S2376 `druid-furor-energy`: a level 85 night elf druid with Furor rank 2 (17058, 66) in the Feral tree.
         * One step: from caster form he enters Cat Form with 20 energy, again with 90, and once more with 90 after the
         * talent's aura is taken off him.
         *
         * `low=<energy>,high=<energy>,none=<energy>`: his energy in Cat Form right after each shift. OK at
         * `low=20,high=66,none=0`: a cat keeps the energy he had, up to Furor's amount. BUG on a tree that fills the
         * new cat's energy and then cuts it to that amount (66 from 20).
         */
        class DruidFurorEnergy : public DruidProofScenario
        {
        public:
            DruidFurorEnergy() : DruidProofScenario("druid-furor-energy", 2376, "druidFurorEnergy") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return TreeTalents(kFeral, { kFuror });
            }

            std::vector<Step> Steps() const override { return { Wait(kActMs) }; }

            /// Cat Form (768) with its passive (3025), Furor (17058), the energy it gives back (17099) and the tree's
            /// Vengeance (84840).
            std::vector<SpellPrint> Prints() const override
            {
                return DruidPrints({
// 768: 72 fields, fnv 1e7e342b
{ 768, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 36 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 77 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 17 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 23 }, { "eff2.EffectAuraPeriod", 5000 }, { "eff2.EffectBonusCoefficient", 1065353216 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 3025: 26 fields, fnv 1b2f1172
{ 3025, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 17058: 49 fields, fnv b8fbeec0
{ 17058, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 66 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 132 }, { "eff1.EffectBasePoints", 10 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_1", 8 }, { "eff1.EffectSpellClassMask.Flags2", 4 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 17099: 26 fields, fnv b9f20b57
{ 17099, { { "eff0.present", 1 }, { "eff0.Effect", 30 }, { "eff0.EffectBasePoints", 40 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 3 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 84840: 26 fields, fnv 2a1aaa36
{ 84840, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 17184063488 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead || !p)
                {
                    return;
                }
                bool staged = p->Auras().HasAura(kFuror);
                std::string const low = CatWith(*p, 20, staged);
                std::string const high = CatWith(*p, 90, staged);
                staged = EnterForm(*p, 0) && staged;
                p->Auras().RemoveAurasDueToSpell(kFuror);
                m_value = "low=" + low + ",high=" + high + ",none=" + CatWith(*p, 90, staged);
                m_staged = staged;
                m_rec.Note(m_value);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps) || !m_staged)
                {
                    return "INVALID(the step did not run, he lacks Furor, or his energy or a form was not set)";
                }
                bool const ok = m_value == "low=20,high=66,none=0";
                return m_value + (ok ? "(OK: " : "(BUG: ") +
                       "a cat keeps the energy he had, up to Furor's amount)";
            }

        private:
            static constexpr uint32 kFuror = 17058;
            static constexpr uint32 kActMs = 1500;
            static constexpr size_t kSteps = 1;

            /// His energy in Cat Form, entered from caster form with `energy`; `staged` falls when either was refused.
            static std::string CatWith(Player& p, uint32 energy, bool& staged)
            {
                staged = EnterForm(p, 0) && SetEnergy(p, energy) == energy && staged;
                staged = SwapForm(p, kCat) && staged;
                return std::to_string(p.GetPower(POWER_ENERGY));
            }

            std::string m_value;
            bool m_staged = false;
        };

        /**
         * S2377 `druid-bear-rage`: a level 85 night elf druid with Furor rank 3 (17059, 100%) in the Feral tree.
         * One step: with no rage he enters Bear Form, his rage is set to 50, he leaves the form as the client's cancel
         * does, and he enters it again.
         *
         * `enter=<tenths>,left=<tenths>,again=<tenths>`: his rage after each, in tenths. OK at
         * `enter=100,left=0,again=100`: Furor's 10 rage on entry, and the rage lost on leaving. BUG on a tree where he
         * keeps his rage in caster form (500).
         */
        class DruidBearRage : public DruidProofScenario
        {
        public:
            DruidBearRage() : DruidProofScenario("druid-bear-rage", 2377, "druidBearRage") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return TreeTalents(kFeral, { kFuror });
            }

            std::vector<Step> Steps() const override { return { Wait(kActMs) }; }

            /// Bear Form (5487) with its passives (1178, 21178), Furor (17059), the rage it gives (17057) and the tree's
            /// Vengeance (84840).
            std::vector<SpellPrint> Prints() const override
            {
                return DruidPrints({
// 5487: 72 fields, fnv 0ad8ba6e
{ 5487, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 36 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 5 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 77 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 17 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 142 }, { "eff2.EffectBasePoints", 120 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 1 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 1178: 26 fields, fnv 708e0e18
{ 1178, { { "eff0.present", 0 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 137 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 2 }, { "eff1.EffectMiscValue_1", 4 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 21178: 49 fields, fnv 6307d4e3
{ 21178, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 10 }, { "eff0.EffectBasePoints", 400 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 49 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 17059: 49 fields, fnv 3cb55088
{ 17059, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 132 }, { "eff1.EffectBasePoints", 15 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_1", 8 }, { "eff1.EffectSpellClassMask.Flags2", 4 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 17057: 49 fields, fnv 5aad09bb
{ 17057, { { "eff0.present", 1 }, { "eff0.Effect", 30 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 94 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 84840: 26 fields, fnv 2a1aaa36
{ 84840, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 17184063488 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead || !p)
                {
                    return;
                }
                bool staged = p->Auras().HasAura(kFuror) && EnterForm(*p, 0) && SetRage(*p, 0) == 0;
                staged = SwapForm(*p, kBear) && staged;
                uint32 const enter = p->GetPower(POWER_RAGE);
                staged = SetRage(*p, kHeldRage) == kHeldRage && staged;
                CancelForm(*p);
                staged = p->GetShapeshiftForm() == FORM_NONE && staged;
                uint32 const left = p->GetPower(POWER_RAGE);
                staged = SwapForm(*p, kBear) && staged;
                m_value = "enter=" + std::to_string(enter) + ",left=" + std::to_string(left) +
                          ",again=" + std::to_string(p->GetPower(POWER_RAGE));
                m_staged = staged;
                m_rec.Note(m_value);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps) || !m_staged)
                {
                    return "INVALID(the step did not run, he lacks Furor, or his rage or a form was not set)";
                }
                bool const ok = m_value == "enter=100,left=0,again=100";
                return m_value + (ok ? "(OK: " : "(BUG: ") +
                       "Furor gives 10 rage on entry, and rage is lost on leaving)";
            }

        private:
            static constexpr uint32 kFuror = 17059;
            static constexpr uint32 kHeldRage = 500;        ///< 50 rage, in tenths
            static constexpr uint32 kActMs = 1500;
            static constexpr size_t kSteps = 1;

            std::string m_value;
            bool m_staged = false;
        };
    }

    void RegisterDruidFurorScenarios(Runner& r)
    {
        r.Register(new DruidFurorEnergy());
        r.Register(new DruidBearRage());
    }
}
