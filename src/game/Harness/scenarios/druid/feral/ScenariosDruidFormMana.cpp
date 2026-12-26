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

#include <cstdlib>
#include <string>
#include <vector>

/**
 * @file ScenariosDruidFormMana.cpp
 * @brief A druid's maximum mana in Cat Form: the auras that raise it count there too (2493).
 */

namespace Harness
{
    namespace
    {
        /**
         * S2493 `druid-form-mana`: a level 85 night elf druid with no talents. One step: in Cat Form he gets Furor's
         * rank 3 aura (17059, aura 132: 15% more maximum mana) and then Major Mana (19991, aura 35: 100 more mana);
         * he leaves the form, and both are taken off in caster form.
         *
         * `percent=<maximum in percent of before>,gain=<points>,back=<yes|no>`: the first and the second read in Cat
         * Form, and whether his maximum afterwards is the one before. OK at `percent=115,gain=115,back=yes`: the 100
         * points count with the 15% (within a point, the maximum being cut to a whole number). BUG on a tree that
         * reads them only for the power in use: `percent=100,gain=0,back=no`, the removal in caster form taking what
         * was never given.
         */
        class DruidFormMana : public DruidProofScenario
        {
        public:
            DruidFormMana() : DruidProofScenario("druid-form-mana", 2493, "druidFormMana") {}

        protected:
            std::vector<Step> Steps() const override { return { Wait(kActMs) }; }

            /// The two auras, Cat Form (768) and its passive (3025).
            std::vector<SpellPrint> Prints() const override
            {
                return DruidPrints({
// 17059: 49 fields, fnv 3cb55088
{ 17059, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 132 }, { "eff1.EffectBasePoints", 15 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_1", 8 }, { "eff1.EffectSpellClassMask.Flags2", 4 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 19991: 26 fields, fnv 7b1736bc
{ 19991, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 35 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 768: 72 fields, fnv 1e7e342b
{ 768, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 36 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 77 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 17 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 23 }, { "eff2.EffectAuraPeriod", 5000 }, { "eff2.EffectBonusCoefficient", 1065353216 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 3025: 26 fields, fnv 1b2f1172
{ 3025, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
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
                bool staged = EnterForm(*p, kCat) && !p->Auras().HasAura(kFuror) && !p->Auras().HasAura(kMajorMana);
                int64 const before = int64(p->GetMaxPower(POWER_MANA));
                p->CastSpell(p, kFuror, true);
                int64 const raised = int64(p->GetMaxPower(POWER_MANA));
                p->CastSpell(p, kMajorMana, true);
                int64 const added = int64(p->GetMaxPower(POWER_MANA));
                staged = p->Auras().HasAura(kFuror) && p->Auras().HasAura(kMajorMana) && staged;

                staged = EnterForm(*p, 0) && staged;
                p->Auras().RemoveAurasDueToSpell(kMajorMana);
                p->Auras().RemoveAurasDueToSpell(kFuror);
                int64 const after = int64(p->GetMaxPower(POWER_MANA));

                m_staged = staged && before > 0;
                int64 const percent = m_staged ? (raised * 100 + before / 2) / before : 0;
                int64 const gain = added - raised;
                m_ok = percent == 115 && std::llabs(gain - 115) <= 1 && after == before;
                m_value = "percent=" + std::to_string(percent) + ",gain=" + std::to_string(gain) +
                          ",back=" + (after == before ? "yes" : "no");
                m_rec.Note(m_value + " maximum " + Slashed({ before, raised, added, after }));
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps) || !m_staged)
                {
                    return "INVALID(the step did not run, or a form or an aura was refused)";
                }
                return m_value + (m_ok ? "(OK: " : "(BUG: ") + "a cat's maximum mana counts what raises it)";
            }

        private:
            static constexpr uint32 kFuror = 17059;
            static constexpr uint32 kMajorMana = 19991;
            static constexpr uint32 kActMs = 1500;
            static constexpr size_t kSteps = 1;

            std::string m_value;
            bool m_staged = false;
            bool m_ok = false;
        };
    }

    void RegisterDruidFormManaScenarios(Runner& r)
    {
        r.Register(new DruidFormMana());
    }
}
